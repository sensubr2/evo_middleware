/*
Copyright (c) 2002  : NDS - News Digital Systems
---------------------------------------------------------------------------
P R O P R I E T A R Y    &    C O N F I D E N T I A L
---------------------------------------------------------------------------
The copyright of this document is vested in DigiMedia Vision Ltd. without
whose prior written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.
*/

/*
---------------------------------------------------------------------------
Purpose:    This module processes the byte stream to parse caption commands
            and data bytes. The bytes processed by this module is defined in
            section 7 of EIA-708 document.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.18  $$Author:   parryr  $$Date:   Oct 31 2007 12:06:48  $
=========================================================================*/

/*=========================================================================
Header files.
=========================================================================*/

#include <string.h>
#include <semaphore.h>

#include "systemobject.h"
#include "systemobject_clci.h"
#include "systemitc_api.h"
#include "captrans_common.h"
#include "captrans_private_common.h"
#include "captrans_config.h"
#include "captrans_utils.h"
#include "captrans_decode_cc.h"
#include "captrans_decode_cc_private.h"
#include "captrans_decode_cc_attributes.h"

/*==========================================================================
File scope constant definitions.
=========================================================================*/

#define CAPTRANS_DECODE_CC_CEA708_SERVICE_BLOCK_PAYLOAD_SIZE  31U
#define CAPTRANS_DECODE_CC_CEA708_SERVICE_BLOCK_HEADER_SIZE   1U
#define CAPTRANS_DECODE_CC_CEA708_SERVICE_BLOCK_COMMAND_SIZE  2U   /* EXT1 byte and command code. */

#define CAPTRANS_DECODE_CC_CEA708_COMMAND_MAX_DATA_LENGTH     (CAPTRANS_DECODE_CC_CEA708_SERVICE_BLOCK_PAYLOAD_SIZE - \
                                        (CAPTRANS_DECODE_CC_CEA708_SERVICE_BLOCK_HEADER_SIZE + CAPTRANS_DECODE_CC_CEA708_SERVICE_BLOCK_COMMAND_SIZE))

#define CAPTRANS_DECODE_CC_CEA708_UNUSED_COMMAND_CODE         0x95U
#define CAPTRANS_DECODE_CC_CEA708_EXT1_COMMAND_CODE           0x10U

#define CAPTRANS_DECODE_CC_CEA708_SKIP_CHARACTER_CODE         0x00U
#define CAPTRANS_DECODE_CC_CEA708_ETX_CHARACTER_CODE          0x03U


#define CAPTRANS_DECODE_CC_CEA708_UNICODE_UNSUPPORTED_CHARACTER             0x005FU
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_CAPITAL_LIGATURE_OE               0x0152U
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_SMALL_LIGATURE_OE                 0x0153U
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_CAPITAL_S_WITH_CARON              0x0160U
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_SMALL_S_WITH_CARON                0x0161U
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_CAPITAL_Y_WITH_DIAERESIS          0x0178U
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_OPEN_SINGLE_QUOTE                 0x2018U
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_CLOSE_SINGLE_QUOTE                0x2019U
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_OPEN_DOUBLE_QUOTE                 0x201CU
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_CLOSE_DOUBLE_QUOTE                0x201DU
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_BULLET                            0x2022U
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_HORIZONTAL_ELIPSIS                0x2026U
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_SM_SYMBOL                         0x2120U
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_TM_SYMBOL                         0x2122U
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_VULGAR_FRACTION_ONE_EIGHT         0x215BU
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_VULGAR_FRACTION_THREE_EIGHTS      0x215CU
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_VULGAR_FRACTION_FIVE_EIGHTS       0x215DU
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_VULGAR_FRACTION_SEVEN_EIGHTS      0x215EU
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_RIGHT_SQUARE_BRACKET_UPPER_CORNER 0x2510U
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_RIGHT_SQUARE_BRACKET_LOWER_CORNER 0x2518U
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_LEFT_SQUARE_BRACKET_LOWER_CORNER  0x2514U
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_LEFT_SQUARE_BRACKET_UPPER_CORNER  0x250CU
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_BOX_DRAWING_HORIZONTAL_LINE       0x2500U
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_BOX_DRAWING_VERTICAL_LINE         0x2502U
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_SOLID_BLOCK                       0x2588U
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_MUSIC_EIGHTH_NOTE                 0x266AU
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_CC_SYMBOL                         0xEF80U
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_TRANSPARENT_SPACE                 0xFFFDU
#define CAPTRANS_DECODE_CC_CEA708_UNICODE_NON_BREAKABLE_TRANSPARENT_SPACE   0xFFFEU

/*==========================================================================
File scope macros.
=========================================================================*/

#define CAPTRANS_DECODE_CC_CEA708_SECOND_BYTE_COMMAND_MASK(ByteValue)         ((ByteValue) & 0xF8U)

#define CAPTRANS_DECODE_CC_CEA708_IS_SECOND_BYTE_REQUIRED(CommandByte)        ((CommandByte) == CAPTRANS_DECODE_CC_CEA708_EXT1_COMMAND_CODE)

#define CAPTRANS_DECODE_CC_CEA708_IS_THIRD_BYTE_REQUIRED(CommandByte)         ((CAPTRANS_DECODE_CC_CEA708_SECOND_BYTE_COMMAND_MASK(CommandByte) == 0x90U) || \
                                                         (CAPTRANS_DECODE_CC_CEA708_SECOND_BYTE_COMMAND_MASK(CommandByte) == 0x98U))

#define CAPTRANS_DECODE_CC_CEA708_IS_C1_CONTROL_CODE(CommandCode)             ((((CommandCode) & 0xF0U) == 0x80U) || \
                                                         (((CommandCode) & 0xF0U) == 0x90U))

/*=========================================================================
Private (i.e. file scope) structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

typedef struct CAPTRANS_DECODE_CC_CEA708_G2AndG3ToUnicode_tag
{
    uint8_t  ubCharacterCode;
    uint16_t usUnicodeCharacterCode;
} CAPTRANS_DECODE_CC_CEA708_G2AndG3ToUnicodeT;

/*=========================================================================
File scope function prototypes.
=========================================================================*/

static bool CAPTRANS_DECODE_CC_CEA708_ParseNextCommand(CAPTRANS_UTILS_Buffer* ptBufferData,
                                    uint32_t    ulBytesInBuffer,
                                    uint32_t    ulBytesProcessed,
                                    uint8_t    *pubCommand,
                                    uint8_t    *pubCommandDataLength);

static uint8_t CAPTRANS_DECODE_CC_CEA708_ProcessOneByteCommand(uint8_t ubCommand);

static uint8_t CAPTRANS_DECODE_CC_CEA708_ProcessTwoByteCommand(uint8_t ubCommandB1,
                                       uint8_t ubCommandB2);

static uint8_t CAPTRANS_DECODE_CC_CEA708_ProcessThreeByteCommand(uint8_t ubCommandB1,
                                         uint8_t ubCommandB2,
                                         uint8_t ubCommandB3);

static void CAPTRANS_DECODE_CC_CEA708_ProcessUnHandledCommand(CAPTRANS_DECODE_CC_Decoder *decoder,
                                                                const uint8_t* pubCommand,
                                                                uint8_t ubCommandLength);

static void CAPTRANS_DECODE_CC_CEA708_AccumulateCharacter(CAPTRANS_DECODE_CC_Decoder *decoder,
                                                            const uint8_t *pubCommand,
                                                            uint8_t ubCommandLength);

static uint16_t CAPTRANS_DECODE_CC_CEA708_TranslateToUnicode(uint8_t ubG2orG3CharacterCode);

static void CAPTRANS_DECODE_CC_CEA708_ReadParameter(const uint8_t  *pubDataStream,
                              uint8_t  ubLengthInBits,
                              uint16_t *pusByteOffset,
                              uint8_t  *pubBitOffset,
                              uint8_t  *pubParameterValue);


static void CAPTRANS_DECODE_CC_CEA708_OutputDelaySet(CAPTRANS_DECODE_CC_Decoder *decoder, uint8_t ubDelay);
static void CAPTRANS_DECODE_CC_CEA708_OutputDelayReset(CAPTRANS_DECODE_CC_Decoder *decoder);
static void CAPTRANS_DECODE_CC_CEA708_OutputCreateWindow(CAPTRANS_DECODE_CC_Decoder *decoder,
                                                            uint8_t window_id,
                                                            uint8_t priority,
                                                            uint8_t anchorPointId,
                                                            bool useRelativeCoordinates,
                                                            uint8_t anchorVerticalPosition,
                                                            uint8_t anchorHorizontalPosition,
                                                            uint8_t rowCount,
                                                            uint8_t columnCount,
                                                            bool rowLocked,
                                                            bool columnLocked,
                                                            bool visible,
                                                            uint8_t windowStyleId,
                                                            uint8_t penStyleId);
static void CAPTRANS_DECODE_CC_CEA708_OutputDestroyWindow(CAPTRANS_DECODE_CC_Decoder *decoder, uint8_t ubWindowMap);
static void CAPTRANS_DECODE_CC_CEA708_OutputSetActiveWindow(CAPTRANS_DECODE_CC_Decoder *decoder, uint8_t window_id);
static void CAPTRANS_DECODE_CC_CEA708_OutputClearWindow(CAPTRANS_DECODE_CC_Decoder *decoder, uint8_t ubWindowMap);
static void CAPTRANS_DECODE_CC_CEA708_OutputShowWindow(CAPTRANS_DECODE_CC_Decoder *decoder, uint8_t ubWindowMap);
static void CAPTRANS_DECODE_CC_CEA708_OutputHideWindow(CAPTRANS_DECODE_CC_Decoder *decoder, uint8_t ubWindowMap);
static void CAPTRANS_DECODE_CC_CEA708_OutputToggleWindow(CAPTRANS_DECODE_CC_Decoder *decoder, uint8_t ubWindowMap);
static void CAPTRANS_DECODE_CC_CEA708_OutputSetWindowAttributes(CAPTRANS_DECODE_CC_Decoder *decoder,
                                                                uint8_t justification,
                                                                uint8_t printDirection,
                                                                uint8_t scrollDirection,
                                                                bool enableWordWrapping,
                                                                uint8_t displayEffect,
                                                                uint8_t effectDirection,
                                                                uint8_t effectSpeed,
                                                                uint8_t planeColor,
                                                                uint8_t planeOpacity,
                                                                uint8_t borderType,
                                                                uint8_t borderColor);
static void CAPTRANS_DECODE_CC_CEA708_OutputSetPenAttributes(CAPTRANS_DECODE_CC_Decoder *decoder,
                                                                uint8_t penSize,
                                                                uint8_t fontStyle,
                                                                uint8_t captionTag,
                                                                uint8_t offset,
                                                                bool italic,
                                                                bool underlined,
                                                                uint8_t edgeType);

static void CAPTRANS_DECODE_CC_CEA708_OutputSetPenColor(CAPTRANS_DECODE_CC_Decoder *decoder,
                                                        uint8_t ForeGroundColor,
                                                        uint8_t ForeGroundOpacity,
                                                        uint8_t BackGroundColor,
                                                        uint8_t BackGroundOpacity,
                                                        uint8_t edgeColor);
static void CAPTRANS_DECODE_CC_CEA708_OutputSetPenLocation(CAPTRANS_DECODE_CC_Decoder *decoder, uint8_t ubRow, uint8_t ubColumn);
static void CAPTRANS_DECODE_CC_CEA708_OutputRenderCharacter(CAPTRANS_DECODE_CC_Decoder *decoder, uint16_t usCharacterCode);

static void CAPTRANS_DECODE_CC_CEA708_WindowToRegion(const CAPTRANS_DECODE_CC_Decoder *decoder, const CAPTRANS_DECODER_CC_708_Window* window, CAPTRANS_OUTPUT_ATTRIBUTE_Region* region, CAPTRANS_OUTPUT_ATTRIBUTE_Style *region_style);
static bool CAPTRANS_DECODE_CC_CEA708_StyleEqual(const CAPTRANS_DECODER_CC_708_PenStyle *style_a, const CAPTRANS_DECODER_CC_708_PenStyle *style_b);
static void CAPTRANS_DECODE_CC_CEA708_Output(CAPTRANS_DECODE_CC_Decoder *decoder, ClockValue pts);


static void CAPTRANS_DECODE_CC_CEA708_ProcessCaption_CaptionChannelPacket(CAPTRANS_DECODE_CC_Decoder *decoder);
static void CAPTRANS_DECODE_CC_CEA708_ProcessCaption_ServiceBlock(CAPTRANS_DECODE_CC_Decoder *decoder);
static void CAPTRANS_DECODE_CC_CEA708_ProcessCaption_BlockData(CAPTRANS_DECODE_CC_Decoder *decoder);

/*=========================================================================
Local (i.e. static ) variables.
=========================================================================*/

static CAPTRANS_OUTPUT_STYLE_Colour f_captrans_decode_cc_708_colours[] =
{
    {0x00U, 0x00U, 0x00U, 0xFFU}, {0x00U, 0x00U, 0x55U, 0xFFU}, {0x00U, 0x00U, 0xAAU, 0xFFU}, {0x00U, 0x00U, 0xFFU, 0xFFU},
    {0x00U, 0x55U, 0x00U, 0xFFU}, {0x00U, 0x55U, 0x55U, 0xFFU}, {0x00U, 0x55U, 0xAAU, 0xFFU}, {0x00U, 0x55U, 0xFFU, 0xFFU},
    {0x00U, 0xAAU, 0x00U, 0xFFU}, {0x00U, 0xAAU, 0x55U, 0xFFU}, {0x00U, 0xAAU, 0xAAU, 0xFFU}, {0x00U, 0xAAU, 0xFFU, 0xFFU},
    {0x00U, 0xFFU, 0x00U, 0xFFU}, {0x00U, 0xFFU, 0x55U, 0xFFU}, {0x00U, 0xFFU, 0xAAU, 0xFFU}, {0x00U, 0xFFU, 0xFFU, 0xFFU},
    {0x55U, 0x00U, 0x00U, 0xFFU}, {0x55U, 0x00U, 0x55U, 0xFFU}, {0x55U, 0x00U, 0xAAU, 0xFFU}, {0x55U, 0x00U, 0xFFU, 0xFFU},
    {0x55U, 0x55U, 0x00U, 0xFFU}, {0x55U, 0x55U, 0x55U, 0xFFU}, {0x55U, 0x55U, 0xAAU, 0xFFU}, {0x55U, 0x55U, 0xFFU, 0xFFU},
    {0x55U, 0xAAU, 0x00U, 0xFFU}, {0x55U, 0xAAU, 0x55U, 0xFFU}, {0x55U, 0xAAU, 0xAAU, 0xFFU}, {0x55U, 0xAAU, 0xFFU, 0xFFU},
    {0x55U, 0xFFU, 0x00U, 0xFFU}, {0x55U, 0xFFU, 0x55U, 0xFFU}, {0x55U, 0xFFU, 0xAAU, 0xFFU}, {0x55U, 0xFFU, 0xFFU, 0xFFU},
    {0xAAU, 0x00U, 0x00U, 0xFFU}, {0xAAU, 0x00U, 0x55U, 0xFFU}, {0xAAU, 0x00U, 0xAAU, 0xFFU}, {0xAAU, 0x00U, 0xFFU, 0xFFU},
    {0xAAU, 0x55U, 0x00U, 0xFFU}, {0xAAU, 0x55U, 0x55U, 0xFFU}, {0xAAU, 0x55U, 0xAAU, 0xFFU}, {0xAAU, 0x55U, 0xFFU, 0xFFU},
    {0xAAU, 0xAAU, 0x00U, 0xFFU}, {0xAAU, 0xAAU, 0x55U, 0xFFU}, {0xAAU, 0xAAU, 0xAAU, 0xFFU}, {0xAAU, 0xAAU, 0xFFU, 0xFFU},
    {0xAAU, 0xFFU, 0x00U, 0xFFU}, {0xAAU, 0xFFU, 0x55U, 0xFFU}, {0xAAU, 0xFFU, 0xAAU, 0xFFU}, {0xAAU, 0xFFU, 0xFFU, 0xFFU},
    {0xFFU, 0x00U, 0x00U, 0xFFU}, {0xFFU, 0x00U, 0x55U, 0xFFU}, {0xFFU, 0x00U, 0xAAU, 0xFFU}, {0xFFU, 0x00U, 0xFFU, 0xFFU},
    {0xFFU, 0x55U, 0x00U, 0xFFU}, {0xFFU, 0x55U, 0x55U, 0xFFU}, {0xFFU, 0x55U, 0xAAU, 0xFFU}, {0xFFU, 0x55U, 0xFFU, 0xFFU},
    {0xFFU, 0xAAU, 0x00U, 0xFFU}, {0xFFU, 0xAAU, 0x55U, 0xFFU}, {0xFFU, 0xAAU, 0xAAU, 0xFFU}, {0xFFU, 0xAAU, 0xFFU, 0xFFU},
    {0xFFU, 0xFFU, 0x00U, 0xFFU}, {0xFFU, 0xFFU, 0x55U, 0xFFU}, {0xFFU, 0xFFU, 0xAAU, 0xFFU}, {0xFFU, 0xFFU, 0xFFU, 0xFFU}
};

static uint8_t f_captrans_decode_cc_708_opacity[] = {0xFFU, 0x7FU, 0x00U, 0xFFU};


static CAPTRANS_DECODER_CC_708_WindowStyle f_captrans_decode_cc_708_predefined_window_style[] =
{
    /*  justification                               printDirection                                  scrollDirection                                 enableWordWrapping  displayEffect                               effectDirection effectSpeed planeColor      planeOpacity    borderType                              borderColor */
    {   CAPTRANS_DECODE_CC_708_JustificationLeft,   CAPTRANS_DECODE_CC_708_Direction_LeftToRight,   CAPTRANS_DECODE_CC_708_Direction_BottomToTop,   false,              CAPTRANS_DECODE_CC_708_DisplayEffect_Snap,  0U,             0U,         {0x00U, 0x00U, 0x00U, 0xFFU},   CAPTRANS_DECODE_CC_708_EdgeEffect_None, {0x00U, 0x00U, 0x00U, 0xFFU}},
    {   CAPTRANS_DECODE_CC_708_JustificationLeft,   CAPTRANS_DECODE_CC_708_Direction_LeftToRight,   CAPTRANS_DECODE_CC_708_Direction_BottomToTop,   false,              CAPTRANS_DECODE_CC_708_DisplayEffect_Snap,  0U,             0U,         {0x00U, 0x00U, 0x00U, 0x00U},   CAPTRANS_DECODE_CC_708_EdgeEffect_None, {0x00U, 0x00U, 0x00U, 0xFFU}},
    {   CAPTRANS_DECODE_CC_708_JustificationCenter, CAPTRANS_DECODE_CC_708_Direction_LeftToRight,   CAPTRANS_DECODE_CC_708_Direction_BottomToTop,   false,              CAPTRANS_DECODE_CC_708_DisplayEffect_Snap,  0U,             0U,         {0x00U, 0x00U, 0x00U, 0xFFU},   CAPTRANS_DECODE_CC_708_EdgeEffect_None, {0x00U, 0x00U, 0x00U, 0xFFU}},
    {   CAPTRANS_DECODE_CC_708_JustificationLeft,   CAPTRANS_DECODE_CC_708_Direction_LeftToRight,   CAPTRANS_DECODE_CC_708_Direction_BottomToTop,   true,               CAPTRANS_DECODE_CC_708_DisplayEffect_Snap,  0U,             0U,         {0x00U, 0x00U, 0x00U, 0xFFU},   CAPTRANS_DECODE_CC_708_EdgeEffect_None, {0x00U, 0x00U, 0x00U, 0xFFU}},
    {   CAPTRANS_DECODE_CC_708_JustificationLeft,   CAPTRANS_DECODE_CC_708_Direction_LeftToRight,   CAPTRANS_DECODE_CC_708_Direction_BottomToTop,   true,               CAPTRANS_DECODE_CC_708_DisplayEffect_Snap,  0U,             0U,         {0x00U, 0x00U, 0x00U, 0x00U},   CAPTRANS_DECODE_CC_708_EdgeEffect_None, {0x00U, 0x00U, 0x00U, 0xFFU}},
    {   CAPTRANS_DECODE_CC_708_JustificationCenter, CAPTRANS_DECODE_CC_708_Direction_LeftToRight,   CAPTRANS_DECODE_CC_708_Direction_BottomToTop,   true,               CAPTRANS_DECODE_CC_708_DisplayEffect_Snap,  0U,             0U,         {0x00U, 0x00U, 0x00U, 0xFFU},   CAPTRANS_DECODE_CC_708_EdgeEffect_None, {0x00U, 0x00U, 0x00U, 0xFFU}},
    {   CAPTRANS_DECODE_CC_708_JustificationLeft,   CAPTRANS_DECODE_CC_708_Direction_TopToBottom,   CAPTRANS_DECODE_CC_708_Direction_RightToLeft,   false,              CAPTRANS_DECODE_CC_708_DisplayEffect_Snap,  0U,             0U,         {0x00U, 0x00U, 0x00U, 0xFFU},   CAPTRANS_DECODE_CC_708_EdgeEffect_None, {0x00U, 0x00U, 0x00U, 0xFFU}}
};

static CAPTRANS_DECODER_CC_708_PenStyle f_captrans_decode_cc_708_predefined_pen_style[] =
{
    /*  size                                    font_style                                      offset                                  italic  underline   edge_type                               ForeGroundColor ForeGroundOpacity   BackGroundColor BackGroundOpacity   EdgeColor    */
    {   CAPTRANS_DECODE_CC_708_Size_Standard,   CAPTRANS_DECODE_CC_708_FontStyle_MonoSerifs,    CAPTRANS_DECODE_CC_708_Offset_Normal,   false,  false,      CAPTRANS_DECODE_CC_708_EdgeEffect_None, 0x3FU,          0x00U,              0x00U,          0x00U,              0x00U},
    {   CAPTRANS_DECODE_CC_708_Size_Standard,   CAPTRANS_DECODE_CC_708_FontStyle_PropSerifs,    CAPTRANS_DECODE_CC_708_Offset_Normal,   false,  false,      CAPTRANS_DECODE_CC_708_EdgeEffect_None, 0x3FU,          0x00U,              0x00U,          0x00U,              0x00U},
    {   CAPTRANS_DECODE_CC_708_Size_Standard,   CAPTRANS_DECODE_CC_708_FontStyle_Mono,          CAPTRANS_DECODE_CC_708_Offset_Normal,   false,  false,      CAPTRANS_DECODE_CC_708_EdgeEffect_None, 0x3FU,          0x00U,              0x00U,          0x00U,              0x00U},
    {   CAPTRANS_DECODE_CC_708_Size_Standard,   CAPTRANS_DECODE_CC_708_FontStyle_Prop,          CAPTRANS_DECODE_CC_708_Offset_Normal,   false,  false,      CAPTRANS_DECODE_CC_708_EdgeEffect_None, 0x3FU,          0x00U,              0x00U,          0x00U,              0x00U},
    {   CAPTRANS_DECODE_CC_708_Size_Standard,   CAPTRANS_DECODE_CC_708_FontStyle_Casual,        CAPTRANS_DECODE_CC_708_Offset_Normal,   false,  false,      CAPTRANS_DECODE_CC_708_EdgeEffect_None, 0x3FU,          0x00U,              0x00U,          0x00U,              0x00U},
    {   CAPTRANS_DECODE_CC_708_Size_Standard,   CAPTRANS_DECODE_CC_708_FontStyle_Prop,          CAPTRANS_DECODE_CC_708_Offset_Normal,   false,  false,      CAPTRANS_DECODE_CC_708_EdgeEffect_None, 0x3FU,          0x00U,              0x00U,          0x00U,              0x00U},
    {   CAPTRANS_DECODE_CC_708_Size_Standard,   CAPTRANS_DECODE_CC_708_FontStyle_Casual,        CAPTRANS_DECODE_CC_708_Offset_Normal,   false,  false,      CAPTRANS_DECODE_CC_708_EdgeEffect_None, 0x3FU,          0x00U,              0x00U,          0x00U,              0x00U},
};

static CAPTRANS_DECODE_CC_CEA708_G2AndG3ToUnicodeT gatTranslateG2AndG3ToUnicode[] =
{
    {0x20U, CAPTRANS_DECODE_CC_CEA708_UNICODE_TRANSPARENT_SPACE},
    {0x21U, CAPTRANS_DECODE_CC_CEA708_UNICODE_NON_BREAKABLE_TRANSPARENT_SPACE},
    {0x25U, CAPTRANS_DECODE_CC_CEA708_UNICODE_HORIZONTAL_ELIPSIS},
    {0x2AU, CAPTRANS_DECODE_CC_CEA708_UNICODE_CAPITAL_S_WITH_CARON},
    {0x2CU, CAPTRANS_DECODE_CC_CEA708_UNICODE_CAPITAL_LIGATURE_OE},
    {0x30U, CAPTRANS_DECODE_CC_CEA708_UNICODE_SOLID_BLOCK},
    {0x31U, CAPTRANS_DECODE_CC_CEA708_UNICODE_OPEN_SINGLE_QUOTE},
    {0x32U, CAPTRANS_DECODE_CC_CEA708_UNICODE_CLOSE_SINGLE_QUOTE},
    {0x33U, CAPTRANS_DECODE_CC_CEA708_UNICODE_OPEN_DOUBLE_QUOTE},
    {0x34U, CAPTRANS_DECODE_CC_CEA708_UNICODE_CLOSE_DOUBLE_QUOTE},
    {0x35U, CAPTRANS_DECODE_CC_CEA708_UNICODE_BULLET},
    {0x39U, CAPTRANS_DECODE_CC_CEA708_UNICODE_TM_SYMBOL},
    {0x3AU, CAPTRANS_DECODE_CC_CEA708_UNICODE_SMALL_S_WITH_CARON},
    {0x3CU, CAPTRANS_DECODE_CC_CEA708_UNICODE_SMALL_LIGATURE_OE},
    {0x3DU, CAPTRANS_DECODE_CC_CEA708_UNICODE_SM_SYMBOL},
    {0x3FU, CAPTRANS_DECODE_CC_CEA708_UNICODE_CAPITAL_Y_WITH_DIAERESIS},
    {0x76U, CAPTRANS_DECODE_CC_CEA708_UNICODE_VULGAR_FRACTION_ONE_EIGHT},
    {0x77U, CAPTRANS_DECODE_CC_CEA708_UNICODE_VULGAR_FRACTION_THREE_EIGHTS},
    {0x78U, CAPTRANS_DECODE_CC_CEA708_UNICODE_VULGAR_FRACTION_FIVE_EIGHTS},
    {0x79U, CAPTRANS_DECODE_CC_CEA708_UNICODE_VULGAR_FRACTION_SEVEN_EIGHTS},
    {0x7AU, CAPTRANS_DECODE_CC_CEA708_UNICODE_BOX_DRAWING_VERTICAL_LINE},
    {0x7BU, CAPTRANS_DECODE_CC_CEA708_UNICODE_RIGHT_SQUARE_BRACKET_UPPER_CORNER},
    {0x7CU, CAPTRANS_DECODE_CC_CEA708_UNICODE_LEFT_SQUARE_BRACKET_LOWER_CORNER},
    {0x7DU, CAPTRANS_DECODE_CC_CEA708_UNICODE_BOX_DRAWING_HORIZONTAL_LINE},
    {0x7EU, CAPTRANS_DECODE_CC_CEA708_UNICODE_RIGHT_SQUARE_BRACKET_LOWER_CORNER},
    {0x7FU, CAPTRANS_DECODE_CC_CEA708_UNICODE_LEFT_SQUARE_BRACKET_UPPER_CORNER},
    {0xA0U, CAPTRANS_DECODE_CC_CEA708_UNICODE_CC_SYMBOL}
};

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

static void CAPTRANS_DECODE_CC_CEA708_OutputDelaySet(CAPTRANS_DECODE_CC_Decoder *decoder, uint8_t ubDelay)
{
    CAPTRANS_ARG_COULD_BE_CONST(decoder);
}

static void CAPTRANS_DECODE_CC_CEA708_OutputDelayReset(CAPTRANS_DECODE_CC_Decoder *decoder)
{
    CAPTRANS_ARG_COULD_BE_CONST(decoder);
}

static void CAPTRANS_DECODE_CC_CEA708_OutputCreateWindow(CAPTRANS_DECODE_CC_Decoder *decoder,
                                                    uint8_t window_id,
                                                    uint8_t priority,
                                                    uint8_t anchorPointId,
                                                    bool useRelativeCoordinates,
                                                    uint8_t anchorVerticalPosition,
                                                    uint8_t anchorHorizontalPosition,
                                                    uint8_t rowCount,
                                                    uint8_t columnCount,
                                                    bool rowLocked,
                                                    bool columnLocked,
                                                    bool visible,
                                                    uint8_t windowStyleId,
                                                    uint8_t penStyleId)
{
    CAPTRANS_DECODER_CC_708_Window* window;
    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_CEA708_OutputCreateWindow");

    if(window_id < CAPTRANS_DECODER_CC_708_NUM_WINDOWS)
    {
        window = &decoder->cea708.window[window_id];

        window->valid = false;
        window->priority = priority;
        window->anchorPointId = anchorPointId;
        window->useRelativeCoordinates = useRelativeCoordinates;
        window->anchorVerticalPosition = anchorVerticalPosition;
        window->anchorHorizontalPosition = anchorHorizontalPosition;
        window->rowCount = rowCount+1U;
        window->columnCount = columnCount+1U;
        window->rowLocked = rowLocked;
        window->columnLocked = columnLocked;
        window->visible = visible;

        window->window_style = f_captrans_decode_cc_708_predefined_window_style[windowStyleId];
        window->pen_style = f_captrans_decode_cc_708_predefined_pen_style[penStyleId];

        window->cur_row = 0U;
        window->cur_col = 0U;

        if(window->cells != NULL)
        {
            (void)CAPTRANS_FREE(window->cells);
        }
        window->cells = (CAPTRANS_DECODER_CC_708_Cell*)CAPTRANS_ALLOC((uint32_t)sizeof(CAPTRANS_DECODER_CC_708_Cell)*((uint32_t)window->rowCount*(uint32_t)window->columnCount));
        if(window->cells != NULL)
        {
            window->valid = true;
            CAPTRANS_MEMSET(window->cells, 0, sizeof(CAPTRANS_DECODER_CC_708_Cell)*((size_t)window->rowCount*(size_t)window->columnCount));

            if(window->visible)
            {
                decoder->update = true;
            }
        }
        decoder->cea708.active_window_id = window_id;
    }
    else
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Invalid window id %u", window_id));
    }
}

static void CAPTRANS_DECODE_CC_CEA708_OutputDestroyWindow(CAPTRANS_DECODE_CC_Decoder *decoder, uint8_t ubWindowMap)
{
    uint8_t w;
    CAPTRANS_DECODER_CC_708_Window* window;
    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_CEA708_OutputDestroyWindow");

    for(w = 0U; w < CAPTRANS_DECODER_CC_708_NUM_WINDOWS; w++)
    {
        if((uint8_t)((uint8_t)1U << w) & ubWindowMap)
        {
            window = &decoder->cea708.window[w];
            if(window->valid)
            {
                window->valid = false;
                window->visible = false;
                if(window->cells != NULL)
                {
                    (void)CAPTRANS_FREE(window->cells);
                    window->cells = NULL;
                }

                decoder->update = true;
            }
        }
    }
}

static void CAPTRANS_DECODE_CC_CEA708_OutputSetActiveWindow(CAPTRANS_DECODE_CC_Decoder *decoder, uint8_t window_id)
{
    decoder->cea708.active_window_id = window_id;
}

static void CAPTRANS_DECODE_CC_CEA708_OutputClearWindow(CAPTRANS_DECODE_CC_Decoder *decoder, uint8_t ubWindowMap)
{
    uint8_t w;
    CAPTRANS_DECODER_CC_708_Window* window;
    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_CEA708_OutputClearWindow");

    for(w = 0U; w < CAPTRANS_DECODER_CC_708_NUM_WINDOWS; w++)
    {
        if((uint8_t)((uint8_t)1U << w) & ubWindowMap)
        {
            window = &decoder->cea708.window[w];
            if(window->valid)
            {
                CAPTRANS_MEMSET(window->cells, 0, sizeof(CAPTRANS_DECODER_CC_708_Cell)*((size_t)window->rowCount*(size_t)window->columnCount));

                if(window->visible)
                {
                    decoder->update = true;
                }
            }
            else
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Invalid window id %u", w));
            }
        }
    }
}

static void CAPTRANS_DECODE_CC_CEA708_OutputShowWindow(CAPTRANS_DECODE_CC_Decoder *decoder, uint8_t ubWindowMap)
{
    uint8_t w;
    CAPTRANS_DECODER_CC_708_Window* window;
    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_CEA708_OutputShowWindow");

    for(w = 0U; w < CAPTRANS_DECODER_CC_708_NUM_WINDOWS; w++)
    {
        if((uint8_t)((uint8_t)1U << w) & ubWindowMap)
        {
            window = &decoder->cea708.window[w];
            if(window->valid)
            {
                if(window->visible == false)
                {
                    window->visible = true;
                    decoder->update = true;
                }
            }
            else
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Invalid window id %u", w));
            }
        }
    }
}

static void CAPTRANS_DECODE_CC_CEA708_OutputHideWindow(CAPTRANS_DECODE_CC_Decoder *decoder, uint8_t ubWindowMap)
{
    uint8_t w;
    CAPTRANS_DECODER_CC_708_Window* window;
    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_CEA708_OutputHideWindow");

    for(w = 0U; w < CAPTRANS_DECODER_CC_708_NUM_WINDOWS; w++)
    {
        if((uint8_t)((uint8_t)1U << w) & ubWindowMap)
        {
            window = &decoder->cea708.window[w];
            if(window->valid)
            {
                if(window->visible == true)
                {
                    window->visible = false;
                    decoder->update = true;
                }
            }
            else
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Invalid window id %u", w));
            }
        }
    }
}

static void CAPTRANS_DECODE_CC_CEA708_OutputToggleWindow(CAPTRANS_DECODE_CC_Decoder *decoder, uint8_t ubWindowMap)
{
    uint8_t w;
    CAPTRANS_DECODER_CC_708_Window* window;
    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_CEA708_OutputToggleWindow");

    for(w = 0U; w < CAPTRANS_DECODER_CC_708_NUM_WINDOWS; w++)
    {
        if((uint8_t)((uint8_t)1U << w) & ubWindowMap)
        {
            window = &decoder->cea708.window[w];
            if(window->valid)
            {
                window->visible = !window->visible;
                decoder->update = true;
            }
            else
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Invalid window id %u", w));
            }
        }
    }
}

static void CAPTRANS_DECODE_CC_CEA708_OutputSetWindowAttributes(CAPTRANS_DECODE_CC_Decoder *decoder,
                                                                uint8_t justification,
                                                                uint8_t printDirection,
                                                                uint8_t scrollDirection,
                                                                bool enableWordWrapping,
                                                                uint8_t displayEffect,
                                                                uint8_t effectDirection,
                                                                uint8_t effectSpeed,
                                                                uint8_t planeColor,
                                                                uint8_t planeOpacity,
                                                                uint8_t borderType,
                                                                uint8_t borderColor)
{
    CAPTRANS_DECODER_CC_708_Window* window;
    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_CEA708_OutputSetWindowAttributes");

    if(decoder->cea708.active_window_id < CAPTRANS_DECODER_CC_708_NUM_WINDOWS)
    {
        window = &decoder->cea708.window[decoder->cea708.active_window_id];

        window->window_style.justification = justification;
        window->window_style.printDirection = printDirection;
        window->window_style.scrollDirection = scrollDirection;
        window->window_style.enableWordWrapping = enableWordWrapping;
        window->window_style.displayEffect = displayEffect;
        window->window_style.effectDirection = effectDirection;
        window->window_style.effectSpeed = effectSpeed;
        window->window_style.fillColor = f_captrans_decode_cc_708_colours[planeColor & 0x3FU];
        window->window_style.fillColor.alpha = f_captrans_decode_cc_708_opacity[planeOpacity & 0x03U];
        window->window_style.borderType = borderType;
        window->window_style.borderColor = f_captrans_decode_cc_708_colours[borderColor & 0x3FU];

        if(window->visible)
        {
            decoder->update = true;
        }
    }
    else
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Invalid window id %u", decoder->cea708.active_window_id));
    }
}

static void CAPTRANS_DECODE_CC_CEA708_OutputSetPenAttributes(CAPTRANS_DECODE_CC_Decoder *decoder,
                                                            uint8_t penSize,
                                                            uint8_t fontStyle,
                                                            uint8_t captionTag,
                                                            uint8_t offset,
                                                            bool italic,
                                                            bool underlined,
                                                            uint8_t edgeType)
{
    CAPTRANS_DECODER_CC_708_Window* window;
    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_CEA708_OutputSetPenAttributes");

    if(decoder->cea708.active_window_id < CAPTRANS_DECODER_CC_708_NUM_WINDOWS)
    {
        window = &decoder->cea708.window[decoder->cea708.active_window_id];
        window->pen_style.penSize = penSize;
        window->pen_style.fontStyle = fontStyle;
        window->pen_style.offset = offset;
        window->pen_style.italic = italic;
        window->pen_style.underlined = underlined;
        window->pen_style.edgeType = edgeType;
    }
    else
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Invalid window id %u", decoder->cea708.active_window_id));
    }
}

static void CAPTRANS_DECODE_CC_CEA708_OutputSetPenColor(CAPTRANS_DECODE_CC_Decoder *decoder,
                                                        uint8_t ForeGroundColor,
                                                        uint8_t ForeGroundOpacity,
                                                        uint8_t BackGroundColor,
                                                        uint8_t BackGroundOpacity,
                                                        uint8_t edgeColor)
{
    CAPTRANS_DECODER_CC_708_Window* window;
    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_CEA708_OutputSetPenColor");

    /* unsupported features */
    CAPTRANS_IGNORE_UNUSED_PARAM(edgeColor);

    if(decoder->cea708.active_window_id < CAPTRANS_DECODER_CC_708_NUM_WINDOWS)
    {
        window = &decoder->cea708.window[decoder->cea708.active_window_id];

        window->pen_style.foreGroundColor   = ForeGroundColor & 0x3FU;
        window->pen_style.foreGroundOpacity = ForeGroundOpacity & 0x03U;
        window->pen_style.backGroundColor   = BackGroundColor & 0x3FU;
        window->pen_style.backGroundOpacity = BackGroundOpacity & 0x03U;
        window->pen_style.edgeColor         = edgeColor & 0x3FU;
    }
    else
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Invalid window id %u", decoder->cea708.active_window_id));
    }
}

static void CAPTRANS_DECODE_CC_CEA708_OutputSetPenLocation(CAPTRANS_DECODE_CC_Decoder *decoder, uint8_t ubRow, uint8_t ubColumn)
{
    CAPTRANS_DECODER_CC_708_Window* window;
    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_CEA708_OutputSetPenLocation");

    if(decoder->cea708.active_window_id < CAPTRANS_DECODER_CC_708_NUM_WINDOWS)
    {
        window = &decoder->cea708.window[decoder->cea708.active_window_id];
        window->cur_row = ubRow;
        window->cur_col = ubColumn;
    }
    else
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Invalid window id %u", decoder->cea708.active_window_id));
    }
}

static void CAPTRANS_DECODE_CC_CEA708_OutputRenderCharacter(CAPTRANS_DECODE_CC_Decoder *decoder, uint16_t usCharacterCode)
{
    CAPTRANS_DECODER_CC_708_Window* window;
    uint32_t r;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_CEA708_OutputRenderCharacter");

    if(decoder->cea708.active_window_id < CAPTRANS_DECODER_CC_708_NUM_WINDOWS)
    {
        window = &decoder->cea708.window[decoder->cea708.active_window_id];
        if(window->valid)
        {
            if((CAPTRANS_DECODE_CC_CEA708_SKIP_CHARACTER_CODE != usCharacterCode) && (CAPTRANS_DECODE_CC_CEA708_ETX_CHARACTER_CODE != usCharacterCode))
            {
                DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_DECODE_CC_CEA708_OutputRenderCharacter Caption:[%02x %c]", usCharacterCode, (char)usCharacterCode));
                /* Future features */
                /* backup to last space and wrap whole words */
                /* justiication */
                /* print direction */
                /* scroll direction */

                if(usCharacterCode == 0x0DU)
                {
                    window->cur_col++;
                    if(window->cur_col >= window->columnCount)
                    {
                        window->cur_col = 0U;
                        window->cur_row++;
                        if(window->cur_row >= window->rowCount)
                        {
                            for(r = 1U; r < window->rowCount; r++)
                            {
                                CAPTRANS_MEMCPY(&window->cells[((uint32_t)window->rowCount*(r-1U))], &window->cells[((uint32_t)window->rowCount*r)], (size_t)window->columnCount * sizeof(CAPTRANS_DECODER_CC_708_Cell));
                            }
                            window->cur_row = window->rowCount - 1U;
                        }
                    }
                }
                else
                {
                    if((usCharacterCode == CAPTRANS_DECODE_CC_CEA708_UNICODE_TRANSPARENT_SPACE) || (usCharacterCode == CAPTRANS_DECODE_CC_CEA708_UNICODE_NON_BREAKABLE_TRANSPARENT_SPACE))
                    {
                        window->cells[((uint32_t)window->columnCount*(uint32_t)window->cur_row)+(uint32_t)window->cur_col].visible = false;
                        window->cells[((uint32_t)window->columnCount*(uint32_t)window->cur_row)+(uint32_t)window->cur_col].code = usCharacterCode;
                    }
                    else
                    {
                        CAPTRANS_MEMCPY(&window->cells[((uint32_t)window->columnCount*(uint32_t)window->cur_row)+(uint32_t)window->cur_col].style, &window->pen_style, sizeof(window->pen_style));
                        window->cells[((uint32_t)window->columnCount*(uint32_t)window->cur_row)+(uint32_t)window->cur_col].visible = true;
                        window->cells[((uint32_t)window->columnCount*(uint32_t)window->cur_row)+(uint32_t)window->cur_col].code = usCharacterCode;
                    }
                    window->cur_col++;
                    if(window->cur_col >= window->columnCount)
                    {

                        window->cur_col = 0U;
                        window->cur_row++;
                        if(window->cur_row >= window->rowCount)
                        {
                            for(r = 1U; r < window->rowCount; r++)
                            {
                                CAPTRANS_MEMCPY(&window->cells[((uint32_t)window->columnCount*(r-1U))], &window->cells[((uint32_t)window->rowCount*r)], (size_t)window->columnCount * sizeof(CAPTRANS_DECODER_CC_708_Cell));
                            }
                            window->cur_row = window->rowCount - 1U;
                            CAPTRANS_MEMSET(&window->cells[((uint32_t)window->columnCount*(uint32_t)window->cur_row)], 0, (size_t)window->columnCount * sizeof(CAPTRANS_DECODER_CC_708_Cell));
                        }
                    }
                }

                if(window->visible)
                {
                    decoder->update = true;
                }
            }
        }
    }
    else
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Invalid window id %u", decoder->cea708.active_window_id));
    }
}

static void CAPTRANS_DECODE_CC_CEA708_WindowToRegion(const CAPTRANS_DECODE_CC_Decoder *decoder, const CAPTRANS_DECODER_CC_708_Window* window, CAPTRANS_OUTPUT_ATTRIBUTE_Region* region, CAPTRANS_OUTPUT_ATTRIBUTE_Style *region_style)
{
    region->width = (uint32_t)window->columnCount*CAPTRANS_DECODE_CC_708_GRID_CELL_WIDTH;
    region->height = (uint32_t)window->rowCount*CAPTRANS_DECODE_CC_708_GRID_CELL_HEIGHT;
    region->lines = window->rowCount;
    switch(window->anchorPointId)
    {
    case CAPTRANS_DECODE_CC_708_AnchorPoint_UpperLeft:
        region->regionAnchorX = 0U;
        region->regionAnchorY = 0U;
        break;
    case CAPTRANS_DECODE_CC_708_AnchorPoint_UpperCenter:
        region->regionAnchorX = region->width/2U;
        region->regionAnchorY = 0U;
        break;
    case CAPTRANS_DECODE_CC_708_AnchorPoint_UpperRight:
        region->regionAnchorX = region->width;
        region->regionAnchorY = 0U;
        break;
    case CAPTRANS_DECODE_CC_708_AnchorPoint_MidLeft:
        region->regionAnchorX = 0U;
        region->regionAnchorY = region->height/2U;
        break;
    case CAPTRANS_DECODE_CC_708_AnchorPoint_MidCenter:
        region->regionAnchorX = region->width/2U;
        region->regionAnchorY = region->height/2U;
        break;
    case CAPTRANS_DECODE_CC_708_AnchorPoint_MidRight:
        region->regionAnchorX = region->width;
        region->regionAnchorY = region->height/2U;
        break;
    case CAPTRANS_DECODE_CC_708_AnchorPoint_LowerLeft:
        region->regionAnchorX = 0U;
        region->regionAnchorY = region->height;
        break;
    case CAPTRANS_DECODE_CC_708_AnchorPoint_LowerCenter:
        region->regionAnchorX = region->width/2U;
        region->regionAnchorY = region->height;
        break;
    case CAPTRANS_DECODE_CC_708_AnchorPoint_LowerRight:
        region->regionAnchorX = region->width;
        region->regionAnchorY = region->height;
        break;
    default:
        region->regionAnchorX = 0U;
        region->regionAnchorY = 0U;
        break;
    }

    if(window->useRelativeCoordinates)
    {
        region->regionViewportAnchorX = decoder->safe_x + (((uint32_t)window->anchorHorizontalPosition*decoder->safe_width)/100U);
        region->regionViewportAnchorY = decoder->safe_y + (((uint32_t)window->anchorVerticalPosition*decoder->safe_height)/100U);
    }
    else
    {
        region->regionViewportAnchorX = decoder->safe_x + window->anchorHorizontalPosition;
        region->regionViewportAnchorY = decoder->safe_y + window->anchorVerticalPosition;
    }
    /* rowLocked not used */
    /* columnLocked not used */

    CAPTRANS_MEMSET(region_style, 0, sizeof(CAPTRANS_OUTPUT_ATTRIBUTE_Style));

    /* justification used in OutputRenderCharacter */
    /* printDirection used in OutputRenderCharacter */
    /* scrollDirection used in OutputRenderCharacter */
    region_style->wrap = window->window_style.enableWordWrapping;
    /* displayEffect not used */
    /* effectDirection not used */
    /* effectSpeed not used */
    region_style->background = window->window_style.fillColor;
    /* borderType not used */
    /* borderColor not used */
}

static bool CAPTRANS_DECODE_CC_CEA708_StyleEqual(const CAPTRANS_DECODER_CC_708_PenStyle *style_a, const CAPTRANS_DECODER_CC_708_PenStyle *style_b)
{
    bool rv = true;
    if(style_a->foreGroundColor != style_b->foreGroundColor)
    {
        rv = false;
    }
    if(style_a->foreGroundOpacity != style_b->foreGroundOpacity)
    {
        rv = false;
    }
    if(style_a->backGroundColor != style_b->backGroundColor)
    {
        rv = false;
    }
    if(style_a->backGroundOpacity != style_b->backGroundOpacity)
    {
        rv = false;
    }
    return rv;
}

static void CAPTRANS_DECODE_CC_CEA708_Output(CAPTRANS_DECODE_CC_Decoder *decoder, ClockValue pts)
{
    uint32_t i;
    uint32_t j;
    uint32_t r;
    uint32_t cs;
    uint32_t ce;
    uint32_t cse;
    uint32_t x;
    CAPTRANS_DECODER_CC_708_Window* window;
    CAPTRANS_OUTPUT_ATTRIBUTE_Style region_style;
    CAPTRANS_OUTPUT_RegionHandle region_style_handle;
    CAPTRANS_OUTPUT_ATTRIBUTE_Region region;
    CAPTRANS_OUTPUT_RegionHandle region_handle;
    CAPTRANS_OUTPUT_ATTRIBUTE_Cue cue;
    CAPTRANS_OUTPUT_CueHandle cue_handle;
    CAPTRANS_OUTPUT_Span span;
    CAPTRANS_OUTPUT_ATTRIBUTE_Style style;
    CAPTRANS_OUTPUT_RegionHandle style_handle = CAPTRANS_HANDLE_INVALID;
    uint8_t region_id[64U];
    CAPTRANS_DECODER_CC_708_Cell* cells;
    CAPTRANS_DECODER_CC_708_Cell* cell;
    uint32_t span_text_len;
    uint8_t *span_text; /* allow utf16->utf8 and space for '\0' at and */
    uint8_t st_pos;
    CAPTRANS_DECODER_CC_708_PenStyle last_style;
    CAPTRANS_OUTPUT_Time cue_time;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_CEA708_Output");

    CAPTRANS_MEMSET(&last_style, 0, sizeof(last_style));
    CAPTRANS_MEMSET(&cue_time, 0, sizeof(cue_time));

    last_style.foreGroundColor = 0xFFU;
    last_style.foreGroundOpacity = 0xFFU;
    last_style.backGroundColor = 0xFFU;
    last_style.backGroundOpacity = 0xFFU;

    cue_time.pts.high = pts.high;
    cue_time.pts.low = pts.low;

    if(decoder->cea708.open_cue_count != 0U)
    {
        for(i = 0U; i < decoder->cea708.open_cue_count; i++)
        {
            (void)CAPTRANS_OUTPUT_setCueEndTime(decoder->cea708.open_cue_handle[i], &cue_time);
        }
        if(!SYSTEM_STATUS_IS_OK(decoder->post_cue(decoder->control_handle, CAPTRANS_HANDLE_INVALID)))
        {
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to updated pending cues in control"));
        }
        decoder->cea708.open_cue_count = 0U;
    }

    for(i = 0U; i < CAPTRANS_DECODER_CC_708_NUM_WINDOWS; i++)
    {
        for(j = 0U; j < CAPTRANS_DECODER_CC_708_NUM_WINDOWS; j++)
        {
            window = &decoder->cea708.window[j];
            if(window->visible)
            {
                if(window->priority == ((CAPTRANS_DECODER_CC_708_NUM_WINDOWS - 1U) - i))
                {
                    span_text_len = (3U*(uint32_t)window->columnCount)+1U;
                    span_text = CAPTRANS_ALLOC(span_text_len);
                    if(span_text == NULL)
                    {
                        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Out of memory"));
                    }
                    else
                    {
                        CAPTRANS_DECODE_CC_CEA708_WindowToRegion(decoder, window, &region, &region_style);

                        (void)CAPTRANS_OUTPUT_addStyle(decoder->output_handle, &region_style_handle);
                        (void)CAPTRANS_OUTPUT_setStyleAttributes(region_style_handle, &region_style);

                        for(r = 0U; r < window->rowCount; r++)
                        {
                            cells = &window->cells[r*window->columnCount];
                            for (cs = 0U; cs < window->columnCount; cs++)
                            {
                                if (cells[cs].visible)
                                {
                                    for (ce = (cs+1U); ce < window->columnCount; ce++)
                                    {
                                        if (!(cells[ce].visible))
                                        {
                                            break;
                                        }
                                    }

                                    cue.leftToRight = true;
                                    cue.vertical = CAPTRANS_OUTPUT_WritingDirection_Horizontal;
                                    cue.snapToLines = false;
                                    cue.line = r;
                                    cue.position = cs;
                                    cue.size = (uint32_t)ce - (uint32_t)cs;
                                    cue.align = CAPTRANS_OUTPUT_CUE_Align_Left;
                                    (void)CAPTRANS_OUTPUT_addCue(decoder->output_handle, &cue, &cue_handle);
                                    (void)CAPTRANS_OUTPUT_setCueInRegion(cue_handle, decoder->default_region_handle);

                                    for (x = cs; x < ce; x = cse)
                                    {
                                        cell  = &cells[x];
                                        st_pos = 0U;

                                        for (cse = x; cse < ce; cse++)
                                        {
                                            if(!CAPTRANS_DECODE_CC_CEA708_StyleEqual(&cell->style, &cells[x].style))
                                            {
                                                break;
                                            }
                                            /* utf16 to utf8 */
                                            if(st_pos < (span_text_len-3U))
                                            {
                                                if(cells[cse].code < 0x80U)
                                                {
                                                    span_text[st_pos++] = (uint8_t)cells[cse].code;
                                                }
                                                else if(cells[cse].code < 0x800U)
                                                {
                                                    span_text[st_pos++] = (uint8_t)((uint16_t)(cells[cse].code >> 6U ) | 0xC0U);
                                                    span_text[st_pos++] = (uint8_t)((cells[cse].code & 0x3FU ) | 0x80U);
                                                }
                                                else
                                                {
                                                    span_text[st_pos++] = (uint8_t)((uint16_t)(cells[cse].code >> 12U ) | 0xE0U);
                                                    span_text[st_pos++] = (uint8_t)(((uint16_t)(cells[cse].code >> 6U) & 0x3FU) | 0x80U);
                                                    span_text[st_pos++] = (uint8_t)((cells[cse].code & 0x3FU ) | 0x80U);
                                                }
                                            }
                                        }
                                        if(st_pos < span_text_len)
                                        {
                                            span_text[st_pos++] = 0x00U;
                                        }

                                        if(!CAPTRANS_DECODE_CC_CEA708_StyleEqual(&last_style, &cells[x].style))
                                        {
                                            if(style_handle != CAPTRANS_HANDLE_INVALID)
                                            {
                                                (void)CAPTRANS_OUTPUT_removeStyle(style_handle);
                                            }
                                            CAPTRANS_MEMSET(&style, 0, sizeof(CAPTRANS_OUTPUT_ATTRIBUTE_Style));
                                            style.parent_style_handle = decoder->default_style_handle;
                                            style.flags = CAPTRANS_OUTPUT_STYLE_FLAGS_COLOUR | CAPTRANS_OUTPUT_STYLE_FLAGS_BACKGROUND;

                                            style.colour.red = f_captrans_decode_cc_708_colours[cells[x].style.foreGroundColor & 0x3FU].red;
                                            style.colour.green = f_captrans_decode_cc_708_colours[cells[x].style.foreGroundColor & 0x3FU].green;
                                            style.colour.blue = f_captrans_decode_cc_708_colours[cells[x].style.foreGroundColor & 0x3FU].blue;
                                            style.colour.alpha = f_captrans_decode_cc_708_opacity[cells[x].style.foreGroundOpacity & 0x03U];
                                            style.background.red = f_captrans_decode_cc_708_colours[cells[x].style.backGroundColor & 0x3FU].red;
                                            style.background.green = f_captrans_decode_cc_708_colours[cells[x].style.backGroundColor & 0x3FU].green;
                                            style.background.blue = f_captrans_decode_cc_708_colours[cells[x].style.backGroundColor & 0x3FU].blue;
                                            style.background.alpha = f_captrans_decode_cc_708_opacity[cells[x].style.backGroundOpacity& 0x03U];
                                            /* use default font */
                                            style.font_handle = CAPTRANS_HANDLE_INVALID;
                                            (void)CAPTRANS_OUTPUT_addStyle(decoder->output_handle, &style_handle);
                                            (void)CAPTRANS_OUTPUT_setStyleAttributes(style_handle, &style);

                                        }

                                        span.style_handle = style_handle;
                                        span.utf8_text = span_text;

                                        (void)CAPTRANS_OUTPUT_addSpan(cue_handle, &span);

                                    }

                                    cs = (ce-1U);

                                    (void)CAPTRANS_OUTPUT_setCueStartTime(cue_handle, &cue_time);
                                    if(decoder->cea708.open_cue_count < CAPTRANS_DECODE_CC_708_MAX_OPEN_CUES)
                                    {
                                        decoder->cea708.open_cue_handle[decoder->cea708.open_cue_count++] = cue_handle;
                                    }
                                    if(!SYSTEM_STATUS_IS_OK(decoder->post_cue(decoder->control_handle, cue_handle)))
                                    {
                                        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to post cue to control"));
                                    }
                                }
                            }
                        }

                        region.region_id = region_id;
                        region.style_handle = region_style_handle;
                        region.scroll = CAPTRANS_OUTPUT_REGION_Scroll_Unset;

                        (void)CAPTRANS_OUTPUT_addRegion(decoder->output_handle, &region_handle);
                        (void)CAPTRANS_OUTPUT_setRegionAttributes(region_handle, &region);

                        (void)CAPTRANS_OUTPUT_removeStyle(region_style_handle);
                        (void)CAPTRANS_OUTPUT_removeRegion(region_handle);
                        if(style_handle != CAPTRANS_HANDLE_INVALID)
                        {
                            (void)CAPTRANS_OUTPUT_removeStyle(style_handle);
                        }

                        (void)CAPTRANS_FREE(span_text);
                    }
                }
            }
        }
    }
}

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_DECODE_CC_CEA708_ParseNextCommand
*/
static bool CAPTRANS_DECODE_CC_CEA708_ParseNextCommand(CAPTRANS_UTILS_Buffer* ptBufferData,
                                    uint32_t    ulBytesInBuffer,
                                    uint32_t    ulBytesProcessed,
                                    uint8_t    *pubCommand,
                                    uint8_t    *pubCommandDataLength)
{
    bool bReturn = true;
    uint8_t ubAdditionalDataBytes = 0U;
    uint8_t * pubCommandByteOne;
    uint8_t * pubCmdPtr;

    if ((ptBufferData               != NULL) &&
        (pubCommand                 != NULL) &&
        (pubCommandDataLength       != NULL))
    {
        (void)CAPTRANS_UTILS_BufferPeekReadByte(ptBufferData, &pubCommandByteOne);

        if (CAPTRANS_DECODE_CC_CEA708_IS_SECOND_BYTE_REQUIRED(*pubCommandByteOne))
        {
            /* Need second byte to resolve caption command. */
            if ((ulBytesProcessed + 2U) <= ulBytesInBuffer)
            {
                uint8_t * pubCommandByteTwo;

                (void)CAPTRANS_UTILS_BufferPeekReadByte(ptBufferData, &pubCommandByteTwo);

                if (CAPTRANS_DECODE_CC_CEA708_IS_THIRD_BYTE_REQUIRED(*pubCommandByteTwo))
                {
                    /* Need third byte to resolve caption command. */
                    if ((ulBytesProcessed + 3U) <= ulBytesInBuffer)
                    {
                        uint8_t * pubCommandByteThree;

                        (void)CAPTRANS_UTILS_BufferPeekReadByte(ptBufferData, &pubCommandByteThree);

                        ubAdditionalDataBytes = CAPTRANS_DECODE_CC_CEA708_ProcessThreeByteCommand(*pubCommandByteOne,
                                                                            *pubCommandByteTwo,
                                                                            *pubCommandByteThree);
                    }
                    else
                    {
                        /* Third byte not present in the buffer. */
                        bReturn = false;
                    }
                }
                else
                {
                    ubAdditionalDataBytes = CAPTRANS_DECODE_CC_CEA708_ProcessTwoByteCommand(*pubCommandByteOne,
                                                                      *pubCommandByteTwo);
                }
            }
            else
            {
                /* Second byte not present in the buffer. */
                bReturn = false;
            }
        }
        else
        {
            ubAdditionalDataBytes = CAPTRANS_DECODE_CC_CEA708_ProcessOneByteCommand(*pubCommandByteOne);
        }

        if (bReturn)
        {
            if ((ulBytesProcessed + 1U + ubAdditionalDataBytes) > ulBytesInBuffer)
            {
                /* Buffer dose not contain all the bytes associated with the command. */
                bReturn = false;
            }
            else
            {
                (void)CAPTRANS_UTILS_BufferRead(ptBufferData, (uint32_t)(1U + (uint32_t)ubAdditionalDataBytes), &pubCmdPtr);

                if (pubCommand != NULL)
                {
                    if (ubAdditionalDataBytes > CAPTRANS_DECODE_CC_CEA708_COMMAND_MAX_DATA_LENGTH)
                    {
                        /* Too big - probably garbage data */
                        bReturn = false;
                    }
                    else
                    {
                        /* Complete command found. */
                        CAPTRANS_MEMCPY(pubCommand, pubCmdPtr, (size_t)ubAdditionalDataBytes + 1U);
                        *pubCommandDataLength = ubAdditionalDataBytes + 1U;
                    }
                }
                else
                {
                    /* Buffer dose not contain all data bytes. If this happens, there is something wrong
                    with the implementation of CC buffer class. */
                    bReturn = false;
                }
            }
        }
    }
    else
    {
        /* Invalid data. */
        bReturn = false;
    }

    return bReturn;
}

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_DECODE_CC_CEA708_ProcessOneByteCommand
*/
static uint8_t CAPTRANS_DECODE_CC_CEA708_ProcessOneByteCommand(uint8_t ubCommand)
{
    uint8_t ubNumberOfAssociatedDataBytes = 0U;

    switch (ubCommand)
    {
    case 0x11U:
    case 0x12U:
    case 0x13U:
    case 0x14U:
    case 0x15U:
    case 0x16U:
    case 0x17U:
    case 0x88U:
    case 0x89U:
    case 0x8AU:
    case 0x8BU:
    case 0x8CU:
    case 0x8DU:
        ubNumberOfAssociatedDataBytes = 1U;
        break;

    case 0x18U:
    case 0x19U:
    case 0x1AU:
    case 0x1BU:
    case 0x1CU:
    case 0x1DU:
    case 0x1EU:
    case 0x1FU:
    case 0x90U:
    case 0x92U:
        ubNumberOfAssociatedDataBytes = 2U;
        break;

    case 0x91U:
        ubNumberOfAssociatedDataBytes = 3U;
        break;

    case 0x97U:
        ubNumberOfAssociatedDataBytes = 4U;
        break;

    case 0x98U:
    case 0x99U:
    case 0x9AU:
    case 0x9BU:
    case 0x9CU:
    case 0x9DU:
    case 0x9EU:
    case 0x9FU:
        ubNumberOfAssociatedDataBytes = 6U;
        break;

    case 0x80U:
    case 0x81U:
    case 0x82U:
    case 0x83U:
    case 0x84U:
    case 0x85U:
    case 0x86U:
    case 0x87U:
    case 0x8EU:
    case 0x8FU:
    case 0x93U:
    case 0x94U:
    case 0x95U:
    case 0x96U:
    default:
        ubNumberOfAssociatedDataBytes = 0U;
        break;
    }

    return ubNumberOfAssociatedDataBytes;
}

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_DECODE_CC_CEA708_ProcessTwoByteCommand
*/
static uint8_t CAPTRANS_DECODE_CC_CEA708_ProcessTwoByteCommand(uint8_t ubCommandB1,
                                       uint8_t ubCommandB2)
{
    /* The number of data bytes _INCLUDING_ ubCommandB2 as this is part of the data */
    uint8_t ubNumberOfAssociatedDataBytes = 0U;

    if (CAPTRANS_DECODE_CC_CEA708_IS_SECOND_BYTE_REQUIRED(ubCommandB1))
    {
        switch (CAPTRANS_DECODE_CC_CEA708_SECOND_BYTE_COMMAND_MASK(ubCommandB2))
        {
        case 0x20U:
        case 0x28U:
        case 0x30U:
        case 0x38U:
        case 0x40U:
        case 0x48U:
        case 0x50U:
        case 0x58U:
        case 0x60U:
        case 0x68U:
        case 0x70U:
        case 0x78U:

        case 0xA0U:
        case 0xA8U:
        case 0xB0U:
        case 0xB8U:
        case 0xC0U:
        case 0xC8U:
        case 0xD0U:
        case 0xD8U:
        case 0xE0U:
        case 0xE8U:
        case 0xF0U:
        case 0xF8U:
            /* CQ 92219 Add one to the ubNumberOfAssociatedDataBytes To jump over the ETX and Command Byte */
            /* CQ 92220 As above */
            ubNumberOfAssociatedDataBytes = 1U;
            break;

        case 0x00U:
            /* CQ 92219 Add one to the ubNumberOfAssociatedDataBytes To jump over the ETX and Command Byte */
            /* CQ 92220 As above */
            /* CQ 100521, According to spec this is a 0 data byte command, C2 CS [0x00 -> 0x07] */
            /* CQ 100521, but the Sarnoff Stream c66setsa wants us to have 1 extra */
            ubNumberOfAssociatedDataBytes = 2U;
            break;

        case 0x08U:
            /* CQ 92219 Add one to the ubNumberOfAssociatedDataBytes To jump over the ETX and Command Byte */
            /* CQ 92220 As above */
            /* CQ 100521, According to spec this is a 1 data byte command, C2 CS [0x08 -> 0x0F] */
            /* CQ 100521, but the Sarnoff Stream c66setsa wants us to have 1 extra */
            ubNumberOfAssociatedDataBytes = 3U;
            break;

        case 0x10U:
            /* CQ 92219 Add one to the ubNumberOfAssociatedDataBytes To jump over the ETX and Command Byte */
            /* CQ 92220 As above */
            /* CQ 100521, According to spec this is a 2 data byte command, C2 CS [0x10 -> 0x17] */
            /* CQ 100521, but the Sarnoff Stream c66setsa wants us to have 1 extra */
            ubNumberOfAssociatedDataBytes = 4U;
            break;

        case 0x18U:
            /* CQ 92219 Add one to the ubNumberOfAssociatedDataBytes To jump over the ETX and Command Byte */
            /* CQ 92220 As above */
            /* CQ 100521, According to spec this is a 3 data byte command, C2 CS [0x18 -> 0x1F] */
            /* CQ 100521, but the Sarnoff Stream c66setsa wants us to have 1 extra */
            ubNumberOfAssociatedDataBytes = 5U;
            break;

        case 0x80U:
            /* CQ 92219 Add one to the ubNumberOfAssociatedDataBytes To jump over the ETX and Command Byte */
            /* CQ 92220 As above */
            /* CQ 100521, According to spec this is a 4 data byte command, C3 CS [0x80 -> 0x87] */
            /* CQ 100521, but the Sarnoff Stream c66setsa wants us to have 1 extra */
            ubNumberOfAssociatedDataBytes = 6U;
            break;

        case 0x88U:
            /* CQ 92219 Add one to the ubNumberOfAssociatedDataBytes To jump over the ETX and Command Byte */
            /* CQ 92220 As above */
            /* CQ 100521, According to spec this is a 5 data byte command, C3 CS [0x88 -> 0x8F] */
            /* CQ 100521, but the Sarnoff Stream c66setsa wants us to have 1 extra */
            ubNumberOfAssociatedDataBytes = 7U;
            break;

        default:
            ubNumberOfAssociatedDataBytes = 0U;
            break;
        }
    }

    return ubNumberOfAssociatedDataBytes;
}

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_DECODE_CC_CEA708_ProcessThreeByteCommand
*/
static uint8_t CAPTRANS_DECODE_CC_CEA708_ProcessThreeByteCommand(uint8_t ubCommandB1,
                                         uint8_t ubCommandB2,
                                         uint8_t ubCommandB3)
{
    uint8_t ubNumberOfAssociatedDataBytes = 0U;

    if (CAPTRANS_DECODE_CC_CEA708_IS_SECOND_BYTE_REQUIRED(ubCommandB1))
    {
        if (CAPTRANS_DECODE_CC_CEA708_IS_THIRD_BYTE_REQUIRED(ubCommandB2))
        {
            if ((ubCommandB2 & 0xF0U) == 0x90U)
            {
                ubNumberOfAssociatedDataBytes = ubCommandB3 & 0x3FU;
            }
        }
    }

    /* CQ 92220 Add the ETX and Command Byte to the ubNumberOfAssociatedDataBytes + 2 */
    /* CQ 92220 As above */
    return (ubNumberOfAssociatedDataBytes + 2U);
}

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_DECODE_CC_CEA708_ProcessUnHandledCommand
*/
static void CAPTRANS_DECODE_CC_CEA708_ProcessUnHandledCommand(CAPTRANS_DECODE_CC_Decoder *decoder, const uint8_t *pubCommand, uint8_t ubCommandLength)
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_CEA708_ProcessUnHandledCommand");

    if (CAPTRANS_DECODE_CC_CEA708_IS_C1_CONTROL_CODE(pubCommand[0]))
    {
        /* C1 Code Set - Caption Command Control Codes. */
        /* The C1 code set contains captioning command codes (window create, set pen attributes...). */
        /* It comprises of 32 addressable codes that range from 0x80 to 0x9F. */

        switch (pubCommand[0])
        {
        case 0x80U:
        case 0x81U:
        case 0x82U:
        case 0x83U:
        case 0x84U:
        case 0x85U:
        case 0x86U:
        case 0x87U:
            DIAG_LOG_INFO(CAPTRANS_LogID, ("Set current window command[0x%X]",pubCommand[0]));

            /* Set current window (CWx). */
            {
                uint8_t ubWindowIdentifier = pubCommand[0] & 0x07U;

                CAPTRANS_DECODE_CC_CEA708_OutputSetActiveWindow(decoder, ubWindowIdentifier);
            }
            break;

        case 0x88U:
            DIAG_LOG_INFO(CAPTRANS_LogID, ("CLEAR  window command[0x%X]",pubCommand[0]));

           /* Clear Windows (CLW). */
            if (ubCommandLength >= 2U)
            {
                uint8_t ubWindowMap = pubCommand[1];
                CAPTRANS_DECODE_CC_CEA708_OutputClearWindow(decoder, ubWindowMap);
            }
            break;

        case 0x89U:
            DIAG_LOG_INFO(CAPTRANS_LogID, ("DISPLAY  window command[0x%X]",pubCommand[0]));

            /* Display Windows (DSW). */
            if (ubCommandLength >= 2U)
            {
                uint8_t ubWindowMap = pubCommand[1];
                CAPTRANS_DECODE_CC_CEA708_OutputShowWindow(decoder, ubWindowMap);
            }
            break;

        case 0x8AU:

            DIAG_LOG_INFO(CAPTRANS_LogID, ("HIDE  window command[0x%X]",pubCommand[0]));

            /* Hide Windows (HDW). */
            if (ubCommandLength >= 2U)
            {
                uint8_t ubWindowMap = pubCommand[1];
                CAPTRANS_DECODE_CC_CEA708_OutputHideWindow(decoder, ubWindowMap);
            }
            break;

        case 0x8BU:
            DIAG_LOG_INFO(CAPTRANS_LogID, ("TOGGLE  window command[0x%X]",pubCommand[0]));

            /* Toggle Windows (TGW). */
            if (ubCommandLength >= 2U)
            {
                uint8_t ubWindowMap = pubCommand[1];
                CAPTRANS_DECODE_CC_CEA708_OutputToggleWindow(decoder, ubWindowMap);

            }
            break;

        case 0x8CU:
            DIAG_LOG_INFO(CAPTRANS_LogID, ("DELETE  window command[0x%X]",pubCommand[0]));

            /* Delete Windows (DLW). */
            if (ubCommandLength >= 2U)
            {
                uint8_t ubWindowMap = pubCommand[1];
                CAPTRANS_DECODE_CC_CEA708_OutputDestroyWindow(decoder, ubWindowMap);
            }
            break;
        case 0x8DU: /* Delay (DLY).        */
        case 0x8EU: /* Delay Cancel (DLC). */
        case 0x8FU: /* Reset (RST).        */

            DIAG_LOG_INFO(CAPTRANS_LogID, ("DELAY, DELAY_CANCEL,RESET command[0x%X]",pubCommand[0]));
            /*
            These commands are handled when the caption data is parsed.
            So when consuming caption data, these commands are ignored.
            */
            break;

        case 0x90U:

            DIAG_LOG_INFO(CAPTRANS_LogID, ("SPA command[0x%X]",pubCommand[0]));

           /* Set Pen Attributes (SPA). */
            if (ubCommandLength >= 3U)
            {
                uint8_t   ubPenSize;
                uint8_t   ubFontStyle;
                uint8_t   ubCaptionTag;
                uint8_t   ubOffset;
                uint8_t   ubItalic;
                uint8_t   ubUnderlined;
                uint8_t   ubEdgeType;
                bool bItalic;
                bool bUnderlined;

                uint8_t   ubBitOffset  = 0U;
                uint16_t  usByteOffset = 1U;

                /* Populate pen attribute parameters. */
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 4U, &usByteOffset, &ubBitOffset, &ubCaptionTag);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 2U, &usByteOffset, &ubBitOffset, &ubOffset);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 2U, &usByteOffset, &ubBitOffset, &ubPenSize);

                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 1U, &usByteOffset, &ubBitOffset, &ubItalic);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 1U, &usByteOffset, &ubBitOffset, &ubUnderlined);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 3U, &usByteOffset, &ubBitOffset, &ubEdgeType);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 3U, &usByteOffset, &ubBitOffset, &ubFontStyle);

                /* Set flags. */
                bItalic     = (ubItalic)     ? (true) : (false);
                bUnderlined = (ubUnderlined) ? (true) : (false);


                DIAG_LOG_INFO(CAPTRANS_LogID, ("ubPenSize - 0x%X, ubFontStyle - 0x%X",ubPenSize, ubFontStyle));
                CAPTRANS_DECODE_CC_CEA708_OutputSetPenAttributes(decoder,
                                                                ubPenSize,
                                                                ubFontStyle,
                                                                ubCaptionTag,
                                                                ubOffset,
                                                                bItalic,
                                                                bUnderlined,
                                                                ubEdgeType);

            }
            break;

        case 0x91U:
            DIAG_LOG_INFO(CAPTRANS_LogID, ("SPC command[0x%X]",pubCommand[0]));

           /* Set Pen Color (SPC). */
            if (ubCommandLength >= 4U)
            {
                uint8_t ubFGColor;
                uint8_t ubFGOpacity;
                uint8_t ubBGColor;
                uint8_t ubBGOpacity;
                uint8_t ubSkip;
                uint8_t ubEdgeColor;

                uint8_t   ubBitOffset  = 0U;
                uint16_t  usByteOffset = 1U;

                /* Populate pen attribute parameters. */
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 2U, &usByteOffset, &ubBitOffset, &ubFGOpacity);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 6U, &usByteOffset, &ubBitOffset, &ubFGColor);

                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 2U, &usByteOffset, &ubBitOffset, &ubBGOpacity);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 6U, &usByteOffset, &ubBitOffset, &ubBGColor);

                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 2U, &usByteOffset, &ubBitOffset, &ubSkip);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 6U, &usByteOffset, &ubBitOffset, &ubEdgeColor);

                DIAG_LOG_INFO(CAPTRANS_LogID, ("ubFGColor - 0x%X, ubBGColor - 0x%X, ubEdgeColor - 0x%X",
                    ubFGColor, ubBGColor, ubEdgeColor));
                CAPTRANS_DECODE_CC_CEA708_OutputSetPenColor(decoder,
                                                            ubFGColor,
                                                            ubFGOpacity,
                                                            ubBGColor,
                                                            ubBGOpacity,
                                                            ubEdgeColor);
            }
            break;

        case 0x92U:

            DIAG_LOG_INFO(CAPTRANS_LogID, ("SPL command[0x%X]",pubCommand[0]));

            /* Set Pen Location (SPL). */
            if (ubCommandLength >= 3U)
            {
                uint8_t ubRow;
                uint8_t ubColumn;
                uint8_t ubSkip;

                uint8_t   ubBitOffset  = 0U;
                uint16_t  usByteOffset = 1U;

                /* Populate pen attribute parameters. */
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 4U, &usByteOffset, &ubBitOffset, &ubSkip);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 4U, &usByteOffset, &ubBitOffset, &ubRow);

                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 2U, &usByteOffset, &ubBitOffset, &ubSkip);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 6U, &usByteOffset, &ubBitOffset, &ubColumn);

                DIAG_LOG_INFO(CAPTRANS_LogID, ("ubRow - 0x%X, ubColumn - 0x%X", ubRow, ubColumn));
                CAPTRANS_DECODE_CC_CEA708_OutputSetPenLocation(decoder, ubRow, ubColumn);
            }
            break;

        case 0x93U:
        case 0x94U:
        case 0x95U:
        case 0x96U:
            /* Unused command. */
            DIAG_LOG_INFO(CAPTRANS_LogID, ("UNUSED command[0x%X]",pubCommand[0]));

            break;

        case 0x97U:
            DIAG_LOG_INFO(CAPTRANS_LogID, ("SWA command[0x%X]",pubCommand[0]));

           /* Set Window Attributes (SWA). */
            if (ubCommandLength >= 5U)
            {
                uint8_t   ubJustification;
                uint8_t   ubPrintDirection;
                uint8_t   ubScrollDirection;
                uint8_t   ubEnableWordWrapping;
                uint8_t   ubDisplayEffect;
                uint8_t   ubEffectDirection;
                uint8_t   ubEffectSpeed;
                uint8_t   ubPlaneColor;
                uint8_t   ubPlaneOpacity;
                uint8_t   ubBorderType;
                uint8_t   ubBorderColor;
                uint8_t   ubBorderMsbBit;

                bool bEnableWordWrapping;

                uint8_t   ubBitOffset  = 0U;
                uint16_t  usByteOffset = 1U;

                /* Populate pen attribute parameters. */
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 2U, &usByteOffset, &ubBitOffset, &ubPlaneOpacity);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 6U, &usByteOffset, &ubBitOffset, &ubPlaneColor);

                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 2U, &usByteOffset, &ubBitOffset, &ubBorderType);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 6U, &usByteOffset, &ubBitOffset, &ubBorderColor);

                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 1U, &usByteOffset, &ubBitOffset, &ubBorderMsbBit);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 1U, &usByteOffset, &ubBitOffset, &ubEnableWordWrapping);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 2U, &usByteOffset, &ubBitOffset, &ubPrintDirection);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 2U, &usByteOffset, &ubBitOffset, &ubScrollDirection);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 2U, &usByteOffset, &ubBitOffset, &ubJustification);

                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 4U, &usByteOffset, &ubBitOffset, &ubEffectSpeed);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 2U, &usByteOffset, &ubBitOffset, &ubEffectDirection);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 2U, &usByteOffset, &ubBitOffset, &ubDisplayEffect);

                bEnableWordWrapping  = (ubEnableWordWrapping) ? (true) : (false);
                ubBorderType        |= (uint8_t)(ubBorderMsbBit << 2U);
                CAPTRANS_DECODE_CC_CEA708_OutputSetWindowAttributes(decoder,
                                                                    ubJustification,
                                                                    ubPrintDirection,
                                                                    ubScrollDirection,
                                                                    bEnableWordWrapping,
                                                                    ubDisplayEffect,
                                                                    ubEffectDirection,
                                                                    ubEffectSpeed,
                                                                    ubPlaneColor,
                                                                    ubPlaneOpacity,
                                                                    ubBorderType,
                                                                    ubBorderColor);
            }
            break;

        case 0x98U:
        case 0x99U:
        case 0x9AU:
        case 0x9BU:
        case 0x9CU:
        case 0x9DU:
        case 0x9EU:
        case 0x9FU:
            /* Define Window (DFx). */

            DIAG_LOG_INFO(CAPTRANS_LogID, ("DEFINE WINDOW  command[0x%X]",pubCommand[0]));

            if (ubCommandLength >= 7U)
            {
                uint8_t   ubSkip;
                uint8_t   ubPriority;
                uint8_t   ubAnchorPointId;
                uint8_t   ubUseRelativeCoordinates;
                uint8_t   ubAnchorVerticalPosition;
                uint8_t   ubAnchorHorizontalPosition;
                uint8_t   ubRowCount;
                uint8_t   ubColumnCount;
                uint8_t   ubRowLocked;
                uint8_t   ubColumnLocked;
                uint8_t   ubVisible;
                uint8_t   ubWindowStyleId;
                uint8_t   ubPenStyleId;
                uint8_t   ubWindowIdentifier = pubCommand[0] & 0x07U;

                bool bUseRelativeCoordinates;
                bool bRowLocked;
                bool bColumnLocked;
                bool bVisible;

                uint8_t   ubBitOffset  = 0U;
                uint16_t  usByteOffset = 1U;

                /* Populate pen attribute parameters. */
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 2U, &usByteOffset, &ubBitOffset, &ubSkip);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 1U, &usByteOffset, &ubBitOffset, &ubVisible);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 1U, &usByteOffset, &ubBitOffset, &ubRowLocked);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 1U, &usByteOffset, &ubBitOffset, &ubColumnLocked);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 3U, &usByteOffset, &ubBitOffset, &ubPriority);

                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 1U, &usByteOffset, &ubBitOffset, &ubUseRelativeCoordinates);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 7U, &usByteOffset, &ubBitOffset, &ubAnchorVerticalPosition);

                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 8U, &usByteOffset, &ubBitOffset, &ubAnchorHorizontalPosition);

                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 4U, &usByteOffset, &ubBitOffset, &ubAnchorPointId);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 4U, &usByteOffset, &ubBitOffset, &ubRowCount);

                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 2U, &usByteOffset, &ubBitOffset, &ubSkip);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 6U, &usByteOffset, &ubBitOffset, &ubColumnCount);

                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 2U, &usByteOffset, &ubBitOffset, &ubSkip);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 3U, &usByteOffset, &ubBitOffset, &ubWindowStyleId);
                CAPTRANS_DECODE_CC_CEA708_ReadParameter(pubCommand, 3U, &usByteOffset, &ubBitOffset, &ubPenStyleId);

                /* Set flags. */
                bUseRelativeCoordinates = (ubUseRelativeCoordinates) ? (true) : (false);
                bRowLocked              = (ubRowLocked)              ? (true) : (false);
                bColumnLocked           = (ubColumnLocked)           ? (true) : (false);
                bVisible                = (ubVisible)                ? (true) : (false);

                DIAG_LOG_INFO(CAPTRANS_LogID, ("CreateWin - ubRowCount - 0x%X, ubColumnCount - 0x%X, win_id - 0x%X, ubVisible - 0x%X, ubPriority - 0x%X ",
                                                                ubRowCount, ubColumnCount, ubWindowIdentifier, ubVisible,ubPriority));
                CAPTRANS_DECODE_CC_CEA708_OutputCreateWindow(decoder,
                                                                ubWindowIdentifier,
                                                                ubPriority,
                                                                ubAnchorPointId,
                                                                bUseRelativeCoordinates,
                                                                ubAnchorVerticalPosition,
                                                                ubAnchorHorizontalPosition,
                                                                ubRowCount,
                                                                ubColumnCount,
                                                                bRowLocked,
                                                                bColumnLocked,
                                                                bVisible,
                                                                ubWindowStyleId,
                                                                ubPenStyleId);
            }
            break;
        default:
            DIAG_LOG_WARN(CAPTRANS_LogID, ("Unexpected Control Codes pubCommand[0] - 0x%X",pubCommand[0]));
            break;
        }
    }
    else
    {
        CAPTRANS_DECODE_CC_CEA708_AccumulateCharacter(decoder, pubCommand, ubCommandLength);
    }
}

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_DECODE_CC_CEA708_AccumulateCharacter
*/
static void CAPTRANS_DECODE_CC_CEA708_AccumulateCharacter(CAPTRANS_DECODE_CC_Decoder *decoder,
                                                            const uint8_t *pubCommand,
                                                            uint8_t ubCommandLength)
{
    uint16_t usCharacterCode = pubCommand[0];

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_CEA708_AccumulateCharacter");

    if (ubCommandLength > 1U)
    {
        /*
        We have a multi-byte character code, remap it to C1 code space.
        */

        if ((CAPTRANS_DECODE_CC_CEA708_EXT1_COMMAND_CODE == usCharacterCode) && (ubCommandLength == 2U))
        {
            usCharacterCode = CAPTRANS_DECODE_CC_CEA708_TranslateToUnicode(pubCommand[1]);
        }
        else
        {
            /* Extended code(s) from C2 and C3 code sets identified. */
            /* Decoder must skip the whole extended code frame. */
            /* Extended Code Frame: EXT1, ExtCode, <DataN>. */

            usCharacterCode = CAPTRANS_DECODE_CC_CEA708_SKIP_CHARACTER_CODE;
        }
    }
    else
    {
        if (usCharacterCode == 0x7FU)
        {
            usCharacterCode = CAPTRANS_DECODE_CC_CEA708_UNICODE_MUSIC_EIGHTH_NOTE;
        }
        else
        {
            /* Normal unicode character */
        }
    }

    /* Accumulate character. */
    CAPTRANS_DECODE_CC_CEA708_OutputRenderCharacter(decoder, usCharacterCode);
}

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_DECODE_CC_CEA708_TranslateToUnicode
*/
static uint16_t CAPTRANS_DECODE_CC_CEA708_TranslateToUnicode(uint8_t ubG2orG3CharacterCode)
{
    uint16_t  usSearchIndex      = 0U;
    uint16_t  usUnicodeCharacter = CAPTRANS_DECODE_CC_CEA708_UNICODE_UNSUPPORTED_CHARACTER;
    uint16_t  usMaxSearchRange   = (uint16_t)(sizeof(gatTranslateG2AndG3ToUnicode) / (sizeof(gatTranslateG2AndG3ToUnicode[0])));
    bool bCodeTranslated    = false;

    /* Translate G2 / G3 character codes to their unicode equivalent. */
    do
    {
        if (gatTranslateG2AndG3ToUnicode[usSearchIndex].ubCharacterCode == ubG2orG3CharacterCode)
        {
            usUnicodeCharacter = gatTranslateG2AndG3ToUnicode[usSearchIndex].usUnicodeCharacterCode;
            bCodeTranslated    = true;
        }
        else
        {
            usSearchIndex++;
        }

    } while ((bCodeTranslated == false) && (usSearchIndex < usMaxSearchRange));

    return usUnicodeCharacter;
}

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_DECODE_CC_CEA708_ReadParameter
*/
static void CAPTRANS_DECODE_CC_CEA708_ReadParameter(const uint8_t  *pubDataStream,
                              uint8_t  ubLengthInBits,
                              uint16_t *pusByteOffset,
                              uint8_t  *pubBitOffset,
                              uint8_t  *pubParameterValue)
{
    uint32_t ulValue;
    uint8_t ubBitValue;
    uint8_t ubProcessBitIndex = 0U;

    ulValue = 0U;

    do
    {

        /* Get next bit from data stream. */
        ubBitValue = (pubDataStream[*pusByteOffset] & (uint8_t)(0x80U >> *pubBitOffset)) ? (1U) : (0U);

        /* Update bit position. */
        *pubBitOffset = *pubBitOffset + 1U;

        if (*pubBitOffset == 8U)
        {
            /* Out of range bit offset, reset bit offset and increment byte offset. */
            *pubBitOffset  = 0U;
            *pusByteOffset = *pusByteOffset + 1U;
        }
        ulValue = (uint32_t)(ulValue << 0x01U) | ubBitValue;

        ubProcessBitIndex++;
    } while (ubProcessBitIndex < ubLengthInBits);

    *pubParameterValue = (uint8_t) ulValue;
}

/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_DECODE_CC_CEA708_OpenModule
*/
CAPTRANS_STATUS CAPTRANS_DECODE_CC_CEA708_Init(CAPTRANS_DECODE_CC_Decoder *decoder)
{
    CAPTRANS_STATUS status = CAPTRANS_STATUS_OK;
    uint32_t i;

    decoder->default_font.family = (const uint8_t*)"\"Tiresias\",sans-serif";
    decoder->default_font.size = CAPTRANS_DECODE_CC_708_GRID_CELL_HEIGHT;
    decoder->default_font.width= CAPTRANS_DECODE_CC_708_GRID_CELL_WIDTH;
    decoder->default_font.font_style = CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Normal;
    decoder->default_font.bold = false;

    decoder->default_style.parent_style_handle = CAPTRANS_HANDLE_INVALID;
    decoder->default_style.flags = 0U;
    decoder->default_style.wrap = false;

    CAPTRANS_MEMSET(&decoder->default_region, 0, sizeof(decoder->default_region));
    decoder->default_region.region_id = (const uint8_t*)"Default";
    decoder->default_region.regionAnchorX = 0U;
    decoder->default_region.regionAnchorY = 0U;
    decoder->default_region.regionViewportAnchorX = 0U;
    decoder->default_region.regionViewportAnchorY = 0U;
    decoder->default_region.scroll = CAPTRANS_OUTPUT_REGION_Scroll_Unset;

    switch(decoder->wide_aspect_ratio)
    {
    case SYSTEMOBJECT_CLCI_WIDE_ASPECT_RATIO_4_3:
        decoder->safe_x = 0U;
        decoder->safe_y = 15U;
        decoder->safe_width = CAPTRANS_DECODE_CC_708_4_3_GRID_COLUMNS*CAPTRANS_DECODE_CC_708_GRID_CELL_WIDTH;
        decoder->safe_height = CAPTRANS_DECODE_CC_708_4_3_GRID_LINES*CAPTRANS_DECODE_CC_708_GRID_CELL_HEIGHT;
        decoder->default_region.width = CAPTRANS_DECODE_CC_708_4_3_SCREEN_WIDTH;
        decoder->default_region.height = CAPTRANS_DECODE_CC_708_4_3_SCREEN_HEIGHT;
        decoder->default_region.lines = CAPTRANS_DECODE_CC_708_4_3_SCREEN_HEIGHT/CAPTRANS_DECODE_CC_708_GRID_CELL_HEIGHT;
        decoder->default_region.aspect_width = 4U;
        decoder->default_region.aspect_height = 3U;
        decoder->default_region.hard_of_heaing= false;
        break;
    case SYSTEMOBJECT_CLCI_WIDE_ASPECT_RATIO_16_9:
        decoder->safe_x =15U;
        decoder->safe_y = 15U;
        decoder->safe_width = CAPTRANS_DECODE_CC_708_16_9_GRID_COLUMNS*CAPTRANS_DECODE_CC_708_GRID_CELL_WIDTH;
        decoder->safe_height = CAPTRANS_DECODE_CC_708_16_9_GRID_LINES*CAPTRANS_DECODE_CC_708_GRID_CELL_HEIGHT;
        decoder->default_region.width = CAPTRANS_DECODE_CC_708_16_9_SCREEN_WIDTH;
        decoder->default_region.height = CAPTRANS_DECODE_CC_708_16_9_SCREEN_HEIGHT;
        decoder->default_region.lines = CAPTRANS_DECODE_CC_708_16_9_SCREEN_HEIGHT/CAPTRANS_DECODE_CC_708_GRID_CELL_HEIGHT;
        decoder->default_region.aspect_width = 16U;
        decoder->default_region.aspect_height = 9U;
        decoder->default_region.hard_of_heaing= false;
        break;
    default:
        decoder->safe_x = 0U;
        decoder->safe_y = 15U;
        decoder->safe_width = CAPTRANS_DECODE_CC_708_4_3_GRID_COLUMNS*CAPTRANS_DECODE_CC_708_GRID_CELL_WIDTH;
        decoder->safe_height = CAPTRANS_DECODE_CC_708_4_3_GRID_LINES*CAPTRANS_DECODE_CC_708_GRID_CELL_HEIGHT;
        decoder->default_region.width = CAPTRANS_DECODE_CC_708_4_3_SCREEN_WIDTH;
        decoder->default_region.height = CAPTRANS_DECODE_CC_708_4_3_SCREEN_HEIGHT;
        decoder->default_region.lines = CAPTRANS_DECODE_CC_708_4_3_SCREEN_HEIGHT/CAPTRANS_DECODE_CC_708_GRID_CELL_HEIGHT;
        decoder->default_region.aspect_width = 4U;
        decoder->default_region.aspect_height = 3U;
        decoder->default_region.hard_of_heaing= false;
        break;
    }

    decoder->cea708.caption_channel_packet_buf = (uint8_t*)CAPTRANS_ALLOC(CAPTRANS_DECODE_CC_CIRCULAR_BUFFER_SIZE);
    status |= CAPTRANS_UTILS_BufferCreate(CAPTRANS_DECODE_CC_CIRCULAR_BUFFER_SIZE, CAPTRANS_DECODE_CC_RESERVE_BUFFER_SIZE, decoder->cea708.caption_channel_packet_buf, &decoder->cea708.caption_channel_packet);

    decoder->cea708.service_block_buffer_buf = (uint8_t*)CAPTRANS_ALLOC(CAPTRANS_DECODE_CC_CIRCULAR_BUFFER_SIZE);
    status |= CAPTRANS_UTILS_BufferCreate(CAPTRANS_DECODE_CC_CIRCULAR_BUFFER_SIZE, CAPTRANS_DECODE_CC_RESERVE_BUFFER_SIZE, decoder->cea708.service_block_buffer_buf, &decoder->cea708.service_block_buffer);

    decoder->cea708.block_data_buffer_buf = (uint8_t*)CAPTRANS_ALLOC(CAPTRANS_DECODE_CC_CIRCULAR_BUFFER_SIZE);
    status |= CAPTRANS_UTILS_BufferCreate(CAPTRANS_DECODE_CC_CIRCULAR_BUFFER_SIZE, CAPTRANS_DECODE_CC_RESERVE_BUFFER_SIZE, decoder->cea708.block_data_buffer_buf, &decoder->cea708.block_data_buffer);

    CAPTRANS_DECODE_CC_CEA708_OutputDestroyWindow(decoder, 0xFFU); /* pass WindowMap */

    decoder->cea708.active_window_id = 0U;
    for(i = 0U; i < CAPTRANS_DECODER_CC_708_NUM_WINDOWS; i++)
    {
        decoder->cea708.window[i].visible = false;
    }

    return status;
}

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_DECODE_CC_CEA708_CloseModule
*/
CAPTRANS_STATUS CAPTRANS_DECODE_CC_CEA708_Term(CAPTRANS_DECODE_CC_Decoder *decoder)
{
    CAPTRANS_STATUS status = CAPTRANS_STATUS_OK;

    CAPTRANS_DECODE_CC_CEA708_OutputDestroyWindow(decoder, 0xFFU); /* pass WindowMap */

    status |= CAPTRANS_UTILS_BufferDestroy(decoder->cea708.caption_channel_packet);
    (void)CAPTRANS_FREE(decoder->cea708.caption_channel_packet_buf);
    decoder->cea708.caption_channel_packet_buf = NULL;

    status |= CAPTRANS_UTILS_BufferDestroy(decoder->cea708.service_block_buffer);
    (void)CAPTRANS_FREE(decoder->cea708.service_block_buffer_buf);
    decoder->cea708.service_block_buffer_buf = NULL;

    status |= CAPTRANS_UTILS_BufferDestroy(decoder->cea708.block_data_buffer);
    (void)CAPTRANS_FREE(decoder->cea708.block_data_buffer_buf);
    decoder->cea708.block_data_buffer_buf = NULL;

    return status;
}

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_DECODE_CC_CEA708_ProcessCaption_ClosedCaptionDataPacket
*/
void CAPTRANS_DECODE_CC_CEA708_ProcessCaption_ClosedCaptionDataPacket(CAPTRANS_DECODE_CC_Decoder *decoder, ClockValue pts)
{
    bool            bSuccess = true;
    uint8_t*        ptr;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_CEA708_ProcessCaption_ClosedCaptionDataPacket");

    decoder->update = false;

    while (bSuccess == true)
    {
        if(CAPTRANS_UTILS_BufferGetNumberOfBytesUsed(decoder->cea708_cc_data_packet) >= 3U)
        {
            (void)CAPTRANS_UTILS_BufferRead(decoder->cea708_cc_data_packet,3U,&ptr);

            /* cc_valid */
            if((*ptr) & 0x04U)
            {
                switch((*ptr) & 0x03U)
                {
                case 0x00U:
                    /* CEA-608 Field 1 */
                    if(decoder->caption_type== SYSTEMOBJECT_CLCI_CAPTION_TYPE_608)
                    {
                        CAPTRANS_DECODE_CC_DecodeField(decoder, 2U, &ptr[1], false);
                    }
                    break;
                case 0x01U:
                    /* CEA-608 Field 2 */
                    if(decoder->caption_type== SYSTEMOBJECT_CLCI_CAPTION_TYPE_608)
                    {
                        CAPTRANS_DECODE_CC_DecodeField(decoder, 2U, &ptr[1], true);
                    }
                    break;
                case 0x02U:
                    /* CEA-708 Packet Data */
                    if(decoder->caption_type== SYSTEMOBJECT_CLCI_CAPTION_TYPE_708)
                    {
                        (void)CAPTRANS_UTILS_BufferWrite(decoder->cea708.caption_channel_packet, 2U, &ptr[1]);
                    }
                    break;
                case 0x03U:
                    /* CEA-708 Packet Start */
                    if(decoder->caption_type== SYSTEMOBJECT_CLCI_CAPTION_TYPE_708)
                    {
                        CAPTRANS_DECODE_CC_CEA708_ProcessCaption_CaptionChannelPacket(decoder);
                        (void)CAPTRANS_UTILS_BufferWrite(decoder->cea708.caption_channel_packet, 2U, &ptr[1]);
                    }
                    break;
                default:
                    break;
                }
            }
            else
            {
                switch((*ptr) & 0x03U)
                {
                case 0x00U:
                    /* CEA-608 Padding */
                    break;
                case 0x01U:
                    /* CEA-608 Padding */
                    break;
                case 0x02U:
                    /* CEA-708 Flush */
                    if(decoder->caption_type== SYSTEMOBJECT_CLCI_CAPTION_TYPE_708)
                    {
                        CAPTRANS_DECODE_CC_CEA708_ProcessCaption_CaptionChannelPacket(decoder);
                    }
                    break;
                case 0x03U:
                    /* CEA-708 Flush */
                    if(decoder->caption_type== SYSTEMOBJECT_CLCI_CAPTION_TYPE_708)
                    {
                        CAPTRANS_DECODE_CC_CEA708_ProcessCaption_CaptionChannelPacket(decoder);
                    }
                    break;
                default:
                    break;
                }
            }
        }
        else
        {
            bSuccess = false;
        }
    }

    if(decoder->update)
    {
        if(decoder->caption_type== SYSTEMOBJECT_CLCI_CAPTION_TYPE_708)
        {
            CAPTRANS_DECODE_CC_CEA708_Output(decoder,pts);
        }
        else if(decoder->caption_type== SYSTEMOBJECT_CLCI_CAPTION_TYPE_608)
        {
            CAPTRANS_DECODE_CC_CEA608_Output(decoder,pts);
        }
        else
        {
            /* Unhandled type */
        }
        decoder->update = false;
    }
}

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_DECODE_CC_CEA708_ProcessCaption_CaptionChannelPacket
*/
static void CAPTRANS_DECODE_CC_CEA708_ProcessCaption_CaptionChannelPacket(CAPTRANS_DECODE_CC_Decoder *decoder)
{
    bool            bSuccess = true;
    uint8_t *       pubPeekByte;
    uint8_t         packet_size;
    uint8_t*        ptr;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_CEA708_ProcessCaption_CaptionChannelPacket");

    while (bSuccess == true)
    {
        /* Reset peek pointer to peek bytes starting from the read pointer. */
        (void)CAPTRANS_UTILS_BufferResetPeekPtr(decoder->cea708.caption_channel_packet);

        if(CAPTRANS_UTILS_BufferGetNumberOfBytesUsed(decoder->cea708.caption_channel_packet) > 0U)
        {
            (void)CAPTRANS_UTILS_BufferPeekReadByte(decoder->cea708.caption_channel_packet, &pubPeekByte);
            packet_size = *pubPeekByte & 0x3FU;
            if(packet_size == 0U)
            {
                packet_size = 128U;
            }
            else
            {
                packet_size = (uint8_t)(packet_size << 1U);
            }
            if(CAPTRANS_UTILS_BufferGetNumberOfBytesUsed(decoder->cea708.caption_channel_packet) >= packet_size)
            {
                (void)CAPTRANS_UTILS_BufferRead(decoder->cea708.caption_channel_packet,(uint32_t)packet_size,&ptr);
                ptr++;
                (void)CAPTRANS_UTILS_BufferWrite(decoder->cea708.service_block_buffer, ((uint32_t)packet_size - 1U), ptr);
                CAPTRANS_DECODE_CC_CEA708_ProcessCaption_ServiceBlock(decoder);
            }
            else
            {
                bSuccess = false;
            }
        }
        else
        {
            bSuccess = false;
        }
    }

}

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_DECODE_CC_CEA708_ProcessCaption_PacketData
*/
static void CAPTRANS_DECODE_CC_CEA708_ProcessCaption_ServiceBlock(CAPTRANS_DECODE_CC_Decoder *decoder)
{
    bool            bSuccess = true;
    uint8_t *       pubPeekByte;
    uint8_t         block_size;
    uint8_t         service_number;
    uint8_t*        ptr;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_CEA708_ProcessCaption_ServiceBlock");

    while (bSuccess == true)
    {
        /* Reset peek pointer to peek bytes starting from the read pointer. */
        (void)CAPTRANS_UTILS_BufferResetPeekPtr(decoder->cea708.service_block_buffer);

        (void)CAPTRANS_UTILS_BufferPeekReadByte(decoder->cea708.service_block_buffer, &pubPeekByte);
        block_size = *pubPeekByte & 0x1FU;
        service_number = (uint8_t)(*pubPeekByte >> 5U) & 0x07U;
        if((service_number == 7U) && (block_size != 0U))
        {
            block_size++;
        }
        if(CAPTRANS_UTILS_BufferGetNumberOfBytesUsed(decoder->cea708.service_block_buffer) >= ((uint32_t)block_size + 1U))
        {
            (void)CAPTRANS_UTILS_BufferRead(decoder->cea708.service_block_buffer,((uint32_t)block_size + 1U),&ptr);
            ptr++;
            if((service_number == 7U) && (block_size != 0U))
            {
                service_number = (*ptr) & 0x3FU;
                ptr++;
                block_size--;
            }
            if(service_number == decoder->caption_service_number)
            {
                (void)CAPTRANS_UTILS_BufferWrite(decoder->cea708.block_data_buffer, (uint32_t)block_size, ptr);
                CAPTRANS_DECODE_CC_CEA708_ProcessCaption_BlockData(decoder);
            }
        }
        else
        {
            bSuccess = false;
        }
    }
}

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_DECODE_CC_CEA708_ProcessCaption_BlockData
*/
static void CAPTRANS_DECODE_CC_CEA708_ProcessCaption_BlockData(CAPTRANS_DECODE_CC_Decoder *decoder)
{
    uint32_t        ulBytesInBuffer;
    bool            bSuccess                 = true;
    uint32_t        ulNumberOfBytesProcessed = 0U;
    uint8_t aubCaptionCommand[CAPTRANS_DECODE_CC_CEA708_COMMAND_MAX_DATA_LENGTH];
    uint8_t ubCaptionCommandLength;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_CC_CEA708_ProcessCaption_BlockData");
    CAPTRANS_ARG_COULD_BE_CONST(decoder);

    ulBytesInBuffer = decoder->cea708.block_data_buffer->ulBufferBytesUsed;

    while ((bSuccess        == true)  &&
           (ulNumberOfBytesProcessed < ulBytesInBuffer))
    {


        /* Reset peek pointer to peek bytes starting from the read pointer. */
        (void)CAPTRANS_UTILS_BufferResetPeekPtr(decoder->cea708.block_data_buffer);

        /* Check for complete command in the buffer. */
        bSuccess = CAPTRANS_DECODE_CC_CEA708_ParseNextCommand(decoder->cea708.block_data_buffer,
                                        ulBytesInBuffer,
                                        ulNumberOfBytesProcessed,
                                        aubCaptionCommand,
                                        &ubCaptionCommandLength);

        if (bSuccess)
        {
            /* Is the command handled by the coding layer? */

            switch (aubCaptionCommand[0])
            {

            case 0x8DU:  /* Delay Command. */

                DIAG_LOG_INFO(CAPTRANS_LogID, ("DELAY Command"));
                if (aubCaptionCommand[1] != 0U)
                {
                    /* Setup delay. */
                    CAPTRANS_DECODE_CC_CEA708_OutputDelaySet(decoder, aubCaptionCommand[1]);
                }
                break;

            case 0x8EU:  /* Cancel Command. */
                DIAG_LOG_INFO(CAPTRANS_LogID, ("CANCEL Command"));

                /* Active delay has been cancelled. We will overwrite the cancel command
                with unused command code. */
                aubCaptionCommand[0] = CAPTRANS_DECODE_CC_CEA708_UNUSED_COMMAND_CODE;

                /* Cancel delay. */
                CAPTRANS_DECODE_CC_CEA708_OutputDelayReset(decoder);
                break;

            case 0x8FU:  /* Reset Command. */

                DIAG_LOG_INFO(CAPTRANS_LogID, ("RESET Command"));

                /* Cancel delay timer. */
                CAPTRANS_DECODE_CC_CEA708_OutputDelayReset(decoder);

                /* Reset coding layer. */
                CAPTRANS_DECODE_CC_CEA708_OutputDestroyWindow(decoder, 0xFFU); /* pass WindowMap */
                break;

            default:    /* Command not handled by coding layer, forward it on. */
                /* Forward the data on to be processed. */
                CAPTRANS_DECODE_CC_CEA708_ProcessUnHandledCommand(decoder, aubCaptionCommand, ubCaptionCommandLength);
                break;
            }

            /* Update number of bytes processed from the buffer. */
            ulNumberOfBytesProcessed += ((uint32_t)ubCaptionCommandLength);
        }
        else
        {
            /* Failed to acquire command from buffer. */
        }
    }
}

/***************************************************************************/
/*=========================================================================
End of File.
=========================================================================*/

