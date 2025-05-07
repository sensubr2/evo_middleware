/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core_4_0
*  Task/Module Name    :  SUBTITLE.
*  File Name           :  stcbwrp.h
*  Author              :  Karuppaiya.K
*  Originated          :  5/6/2010
*
*  Description         : This file contains Callback Function Pointers for all graphics interface functionality
*                                 and wrapper functions for DV2 & DV3 interface, to improve the code readablity/modularity.
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   KaruppaiyaK  $$Date:   21 07 2010 15:51:24  $
*
******************************************************************************/

#ifndef STCBWRP_INCLUDED
#define STCBWRP_INCLUDED

typedef struct sub_cb_actions
{

    STATUS (*SubCbActionCreate)(
                        const OSDAREA *osdarea,
                        TAG *go_tag,
                        USHORT num_colours,
                        GRAPHIC_OBJ_TYPE go_type,
                        const GraphicObjectV2 *subtitle_object);

    STATUS (*SubCbActionDrawRow)(
                        TAG go_tag,
                        USHORT x,
                        USHORT y,
                        UBYTE *indata,
                        USHORT width,
                        BOOLEAN align_buffer);

    STATUS (*SubCbActionDisplay)(
                        TAG area_tag,
                        USHORT *tag_index);

    TAG (*SubCbActionMove)(
                        TAG area_tag,
                        HNDRG i_HNDRG,
                        PG_REGION *pg_region);

    STATUS (*SubCbActionRemove)(TAG area_tag);

    STATUS (*SubCbActionClear)(
                        TAG go_tag,
                        UBYTE bg_colour);

    STATUS (*SubCbActionGetBPP)(
                        TAG go_tag,
                        BPP *bits_per_pixel);

    STATUS (*SubCbActionCalcDelay)(long *signed_diff);

    /* Will be valid if the system has old graphics engine */
    STATUS (*SubCbActionCompPopulate)(
                        TAG area_tag,
                        USHORT *tag_index);

    /*  Will be valid if the system has old graphics engine */
    STATUS (*SubCbActionCompDisplay)(void);

    /*  Will be valid if the system has old graphics engine */
    STATUS (*SubCbActionCompReset)(void);

    STATUS (*SubCbActionFillColour)(TAG go_tag, ULONG bg_colour);

    /* Additional interfaces related to Closed Caption implementation*/
    STATUS (*SubCbActionDrawTextTrueColor)(
                        TAG go_tag,
                        USHORT x,
                        USHORT y,
                        USHORT width,
                        USHORT height,
                        const UBYTE * string,
                        const void * font_format);

    STATUS (*SubCbActionMoveAreaInWindow)(
                        TAG go_tag,
                        USHORT source_x,
                        USHORT source_y,
                        USHORT source_w,
                        USHORT source_h,
                        USHORT dest_x,
                        USHORT dest_y,
                        ULONG fill_color);

    STATUS (*SubCbActionGetFontHeight)(
                        USHORT * height,
                        void * font_format);

    STATUS (*SubCbActionGetStringWidth)(
                        USHORT * width,
                        UBYTE * string,
                        void * font_format);

    STATUS (*SubCbActionShowWindow)(TAG go_tag);

    STATUS (*SubCbActionHideWindow)(TAG go_tag);

    STATUS (*SubCbActionSetZOrder)(
                        TAG go_tag,
                        UBYTE zOrder);

    STATUS (*SubCbActionFillRect)(
                        TAG go_tag,
                        USHORT x,
                        USHORT y,
                        USHORT w,
                        USHORT h,
                        ULONG fill_color);

    STATUS (*SubCbActionDrawImage)(
                        TAG go_tag,
                        USHORT x,
                        USHORT y,
                        UBYTE* imageData,
                        ULONG imageDataSize);

    STATUS (*SubCbActionReadDimensionFromImageHeader)(
                        UBYTE* imageData,
                        ULONG imageDataSize,
                        USHORT *aWidth,
                        USHORT *aHeight);

    STATUS (*SubCbActionRePosition)(
                        TAG go_tag,
                        USHORT x,
                        USHORT y);

    STATUS (*SubCbActionGetDisplayState)(
                        int32_t * display_state);

}SUB_CB_ACTIONS;

/* DV3 functionalities */
STATUS SubCbActionGetDisplayStateDVX(
                        int32_t * display_state);

STATUS SubCbActionRePositionDVX(
                        TAG go_tag,
                        USHORT x,
                        USHORT y);

STATUS SubCbActionReadDimensionFromImageHeaderDVX(
                        UBYTE* imageData,
                        ULONG imageDataSize,
                        USHORT *aWidth,
                        USHORT *aHeight);

STATUS SubCbActionDrawImageDVX(
                        TAG go_tag,
                        USHORT x,
                        USHORT y,
                        UBYTE* imageData,
                        ULONG imageDataSize);

STATUS SubCbActionCreateDVX(
                        const OSDAREA *osdarea,
                        TAG *go_tag,
                        USHORT num_colours,
                        GRAPHIC_OBJ_TYPE go_type,
                        const GraphicObjectV2 *subtitle_object);

STATUS SubCbActionDrawRowDVX(
                        TAG go_tag,
                        USHORT x,
                        USHORT y,
                        UBYTE *indata,
                        USHORT width,
                        BOOLEAN align_buffer);

STATUS SubCbActionDisplayDVX(
                        TAG area_tag,
                        USHORT *tag_index);

TAG SubCbActionMoveDVX(
                        TAG area_tag,
                        HNDRG i_HNDRG,
                        PG_REGION *pg_region);

STATUS SubCbActionRemoveDVX(TAG area_tag);

STATUS SubCbActionClearDVX(
                        TAG go_tag,
                        UBYTE bg_colour);

STATUS SubCbActionGetBPPDVX(
                        TAG go_tag,
                        BPP *bits_per_pixel);

STATUS SubCbActionCalcDelayDVX(long *signed_diff);

STATUS SubCbActionCompPopulateDVX(
                        TAG area_tag,
                        USHORT *tag_index);

STATUS SubCbActionCompDisplayDVX(void);

STATUS SubCbActionCompResetDVX(void);

STATUS SubCbActionCompDisplayDummyDVX (void);

STATUS SubCbActionResetDummyDVX (void);

STATUS SubCbActionFillColourDVX(TAG go_tag, ULONG colourInARGB);

STATUS SubCbActionDrawTextTrueColorDVX(
                        TAG go_tag,
                        USHORT x,
                        USHORT y,
                        USHORT width,
                        USHORT height,
                        const UBYTE * string,
                        const void * font_format);

STATUS SubCbActionMoveAreaInWindowDVX(
                        TAG go_tag,
                        USHORT source_x,
                        USHORT source_y,
                        USHORT source_w,
                        USHORT source_h,
                        USHORT dest_x,
                        USHORT dest_y,
                        ULONG fill_color);

STATUS SubCbActionGetFontHeightDVX(
                        USHORT * height,
                        void * font_format);

STATUS SubCbActionGetStringWidthDVX(
                        USHORT * width,
                        UBYTE * string,
                        void * font_format);

STATUS SubCbActionShowWindowDVX(TAG go_tag);

STATUS SubCbActionHideWindowDVX(TAG go_tag);

STATUS SubCbActionSetZOrderDVX(TAG go_tag, UBYTE zOrder);

STATUS SubCbActionFillRectDVX(
                        TAG go_tag,
                        USHORT x,
                        USHORT y,
                        USHORT w,
                        USHORT h,
                        ULONG fill_color);

STATUS SubCbActionDrawTextTrueColorDummyDVX(
                        TAG go_tag,
                        USHORT x,
                        USHORT y,
                        USHORT width,
                        USHORT height,
                        const UBYTE * string,
                        const void * font_format);

STATUS SubCbActionMoveAreaInWindowDummyDVX(
                        TAG go_tag,
                        USHORT source_x,
                        USHORT source_y,
                        USHORT source_w,
                        USHORT source_h,
                        USHORT dest_x,
                        USHORT dest_y,
                        ULONG fill_color);

STATUS SubCbActionGetFontHeightDummyDVX(
                        USHORT * height,
                        void * font_format);

STATUS SubCbActionGetStringWidthDummyDVX(
                        USHORT * width,
                        UBYTE * string,
                        void * font_format);

STATUS SubCbActionShowWindowDummyDVX(TAG go_tag);

STATUS SubCbActionHideWindowDummyDVX(TAG go_tag);

STATUS SubCbActionSetZOrderDummyDVX(TAG go_tag, UBYTE zOrder);

STATUS SubCbActionFillRectDummyDVX(
                        TAG go_tag,
                        USHORT x,
                        USHORT y,
                        USHORT w,
                        USHORT h,
                        ULONG fill_color);

STATUS SubCbActionDisplayDummyDVX(
                        TAG area_tag,
                        USHORT *tag_index);
STATUS SubCbActionDrawImageDummyDVX(
                        TAG go_tag,
                        USHORT x,
                        USHORT y,
                        UBYTE* imageData,
                        ULONG imageDataSize);
STATUS SubCbActionReadDimensionFromImageHeaderDummyDVX(
                        UBYTE* imageData,
                        ULONG imageDataSize,
                        USHORT *aWidth,
                        USHORT *aHeight);

STATUS SubCbActionRePositionDummyDVX(
                        TAG go_tag,
                        USHORT x,
                        USHORT y);
/* DV2 functionalities */
STATUS SubCbActionCreateDV2(
                        const OSDAREA *osdarea,
                        TAG *go_tag,
                        USHORT num_colours,
                        GRAPHIC_OBJ_TYPE go_type,
                        const GraphicObjectV2 *subtitle_object);

STATUS SubCbActionDrawRowDV2(
                        TAG go_tag,
                        USHORT x,
                        USHORT y,
                        UBYTE *indata,
                        USHORT width,
                        BOOLEAN align_buffer);

STATUS SubCbActionDisplayDV2(
                        TAG area_tag,
                        USHORT *tag_index);

TAG SubCbActionMoveDV2(
                        TAG area_tag,
                        HNDRG i_HNDRG,
                        PG_REGION *pg_region);

STATUS SubCbActionRemoveDV2(TAG area_tag);

STATUS SubCbActionClearDV2(
                        TAG go_tag,
                        UBYTE bg_colour);

STATUS SubCbActionGetBPPDV2(
                        TAG go_tag,
                        BPP *bits_per_pixel);

STATUS SubCbActionCalcDelayDV2(long *signed_diff);

STATUS SubCbActionCreateDummyDV2(
                        const OSDAREA *osdarea,
                        TAG *go_tag,
                        USHORT num_colours,
                        GRAPHIC_OBJ_TYPE go_type,
                        const GraphicObjectV2 *subtitle_object);

STATUS SubCbActionDrawRowDummyDV2(
                        TAG go_tag,
                        USHORT x,
                        USHORT y,
                        UBYTE *indata,
                        USHORT width,
                        BOOLEAN align_buffer);

TAG SubCbActionMoveDummyDV2(
                TAG area_tag,
                HNDRG i_HNDRG,
                PG_REGION *pg_region);

STATUS SubCbActionRemoveDummyDV2(TAG area_tag);

STATUS SubCbActionClearDummyDV2(
                        TAG go_tag,
                        UBYTE bg_colour);

STATUS SubCbActionGetBPPDummyDV2(
                        TAG go_tag,
                        BPP *bits_per_pixel);

STATUS SubCbActionCompDisplayDummyDV2 (void);

STATUS SubCbActionCompResetDummyDV2 (void);
STATUS SubCbActionFillColourDummyDV2(TAG go_tag, ULONG colourInARGB);


STATUS SubCbActionDrawTextTrueColorDummyDV2(
                        TAG go_tag,
                        USHORT x,
                        USHORT y,
                        USHORT width,
                        USHORT height,
                        const UBYTE * string,
                        const void * font_format);

STATUS SubCbActionMoveAreaInWindowDummyDV2(
                        TAG go_tag,
                        USHORT source_x,
                        USHORT source_y,
                        USHORT source_w,
                        USHORT source_h,
                        USHORT dest_x,
                        USHORT dest_y,
                        ULONG fill_color);

STATUS SubCbActionGetFontHeightDummyDV2(
                        USHORT * height,
                        void * font_format);

STATUS SubCbActionGetStringWidthDummyDV2(
                        USHORT * width,
                        UBYTE * string,
                        void * font_format);

STATUS SubCbActionShowWindowDummyDV2(TAG go_tag);

STATUS SubCbActionHideWindowDummyDV2(TAG go_tag);

STATUS SubCbActionSetZOrderDummyDV2(TAG go_tag, UBYTE zOrder);

STATUS SubCbActionFillRectDummyDV2(
                        TAG go_tag,
                        USHORT x,
                        USHORT y,
                        USHORT w,
                        USHORT h,
                        ULONG fill_color);

STATUS SubCbActionDisplayDummyDV2(
                        TAG area_tag,
                        USHORT *tag_index);
STATUS SubCbActionDrawImageDummyDV2(
                        TAG go_tag,
                        USHORT x,
                        USHORT y,
                        UBYTE* imageData,
                        ULONG imageDataSize);
STATUS SubCbActionReadDimensionFromImageHeaderDummyDV2(
                        UBYTE* imageData,
                        ULONG imageDataSize,
                        USHORT *aWidth,
                        USHORT *aHeight);

STATUS SubCbActionRePositionDummyDV2(
                        TAG go_tag,
                        USHORT x,
                        USHORT y);

/* Miscellenous */
void AlignDrawBuffer(
                        BPP bits_per_pixel,
                        USHORT start_x,
                        USHORT output_length);

void ConfirmRegionPosition(
                        PG_REGION *pg_region,
                        RG_HEADER *rg_header);

void SetSubtitleActionCallback(void);
void SetNativeRenderSupport(void);
BOOLEAN GetNativeRenderSupport(void);
#endif /* STCBWRP_INCLUDED */

