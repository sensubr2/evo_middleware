/**
 *  Copyright (c) Synamedia Limited 2020
 *
 *  P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  Synamedia Limited and may not be used except in accordance with the terms
 *  of the licence that you have entered into with Synamedia Limited.
 *  Use of this material without an express license from Synamedia Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 */

#include "n3t008.h"
#include <stdio.h>
#include "type.h"
#include "apitype.h"
#include "davinciapi.h"
#include "apigui.h"
#include "api_dvci.h"
#include "cdi_covertFP_interface.h"
#include "covertfpapp.h"
#if CORE >= 40
#define CORE_4_USED
#endif
#ifdef CORE_4_USED
#include "apixdbg.h"
#include "coredbg.h"
#endif
#include "apicagen.h"
#include "apicaprv.h"
#include "cautil.h"

#define COV_FP_BYTES_PER_PIXEL 4
#define COV_FP_MINIMUM_LINES 1
#define COV_FP_PIXELS_PER_BYTE 8
#define COV_FP_PIXELS_TO_BYTE 8
#define COV_FP_BITS_PER_BYTE 8
#define COV_FP_BLACK_COLOR_PIXEL_VALUE  0xFF000000
#define COV_FP_WHITE_COLOR_PIXEL_VALUE  0xFFFFFFFF
#define COV_FP_OSD_WIDTH_LENGTH 2
#define COV_FP_OSD_HEIGHT_LENGTH 2

#define FINGERPRINT_TAG_BUFFER_LENGTH_OFFSET 1
#define FINGERPRINT_TAG_AND_BUFFER_PARAM_LENGTH 3

#define FINGERPRINT_PRESENTATION_INFO_TAG_OFFSET 0
#define FINGERPRINT_PRESENTATION_INFO_TAG_LENGTH 1

#define COV_FP_FINGERPRINT_PRESENTATION_INFO_TAG_BUFFER_LENGTH_OFFSET (FINGERPRINT_PRESENTATION_INFO_TAG_OFFSET + FINGERPRINT_PRESENTATION_INFO_TAG_LENGTH)
#define COV_FP_FINGERPRINT_PRESENTATION_INFO_TAG_BUFFER_LENGTH 2

#define COV_FP_REVISION_ID_OFFSET (COV_FP_FINGERPRINT_PRESENTATION_INFO_TAG_BUFFER_LENGTH_OFFSET + \
                                  COV_FP_FINGERPRINT_PRESENTATION_INFO_TAG_BUFFER_LENGTH)
#define COV_FP_REVISION_ID_LENGTH 4

#define COV_FP_SCREEN_DIMENSION_OFFSET (COV_FP_REVISION_ID_OFFSET + COV_FP_REVISION_ID_LENGTH)
#define COV_FP_SCREEN_DIMENSION_LENGTH 4

#define COV_FP_FINGERPRINT_REQUEST_TAG_OFFSET 0
#define COV_FP_FINGERPRINT_REQUEST_TAG_LENGTH 1

#define COV_FP_FINGERPRINT_REQUEST_TAG_BUFFER_LENGTH_OFFSET (COV_FP_FINGERPRINT_REQUEST_TAG_OFFSET + COV_FP_FINGERPRINT_REQUEST_TAG_LENGTH)
#define COV_FP_FINGERPRINT_REQUEST_TAG_BUFFER_LENGTH 2


#define COV_FP_X_CONNECTION_OFFSET (COV_FP_FINGERPRINT_REQUEST_TAG_BUFFER_LENGTH_OFFSET + COV_FP_FINGERPRINT_REQUEST_TAG_BUFFER_LENGTH)
#define COV_FP_X_CONNECTION_LENGTH 4

#define COV_FP_PRESENTATION_DURATION_OFFSET (COV_FP_X_CONNECTION_OFFSET + COV_FP_X_CONNECTION_LENGTH)
#define COV_FP_PRESENTATION_DURATION_LENGTH 1

#define COV_FP_BITMAP_LEFT_OFFSET (COV_FP_PRESENTATION_DURATION_OFFSET + COV_FP_PRESENTATION_DURATION_LENGTH)
#define COV_FP_BITMAP_LEFT_LENGTH 2

#define COV_FP_INITIAL_LINE_NO_OFFSET (COV_FP_BITMAP_LEFT_OFFSET + COV_FP_BITMAP_LEFT_LENGTH)
#define COV_FP_INITIAL_LINE_NO_LENGTH 2

#define COV_FP_NO_OF_REPEAT_LINES_OFFSET (COV_FP_INITIAL_LINE_NO_OFFSET + COV_FP_INITIAL_LINE_NO_LENGTH)
#define COV_FP_NO_OF_REPEAT_LINES_LENGTH 1

#define COV_FP_BITMAP_SIZE_OFFSET (COV_FP_NO_OF_REPEAT_LINES_OFFSET + COV_FP_NO_OF_REPEAT_LINES_LENGTH)
#define COV_FP_BITMAP_SIZE_LENGTH 2

#define COV_FP_BITMAP_DATA_OFFSET (COV_FP_BITMAP_SIZE_OFFSET + COV_FP_BITMAP_SIZE_LENGTH)

/*
current array size is 1280 *4 , max for 1 line for 1280*720 resolution
*/
UBYTE bitmap_decode_data[5120];
static USHORT f_osd_width = 0;
static USHORT f_osd_height = 0;
static unsigned int f_covertfp_tag = 0;
static USHORT f_presentation_duration = 0;
static ULONG f_revision_id = 0;

typedef struct tag_CovertfpInputTags
{
    BOOLEAN presentation_info_tag;
    BOOLEAN request_tag;
}CovertfpInputTags;

typedef struct tag_CovertfpInputData
{
    USHORT bitmap_start_offset ;
    USHORT inital_line_no ;
    UBYTE no_of_repeat_lines ;
    USHORT bitmap_data_length ;
    USHORT bitmap_data_length_in_pixel;
    UBYTE *fp_data_ptr ;
    UBYTE *bitmap_data_ptr ;
    USHORT screen_width;
    USHORT screen_height;
    USHORT presentation_duration ;
    ULONG  revision_id ;
    CovertfpInputTags input_tags;
} CovertfpInputData;



static NDS_STATUS CovertfpDecodeToBuffer(CovertfpInputData *fp_input_data);
static NDS_STATUS CovertfpCreateRegion(CovertfpInputData *fp_input_data);
static NDS_STATUS CovertfpSetRegionVisibility(BOOLEAN visibility);
static NDS_STATUS CovertfpCopyData(CovertfpInputData *fp_input_data);
static NDS_STATUS CovertfpClipInputToBoundary(CovertfpInputData *fp_input_data);
static NDS_STATUS CovertfpParseInputBuffer(int property_length,unsigned char * property_buf,CovertfpInputData *fp_input_data);
static NDS_STATUS CovertfpProcessRequestInfo(CovertfpInputData *fp_input_data );
static NDS_STATUS CovertfpProcessPresentationInfo(CovertfpInputData *fp_input_data ,USHORT *to_continue_process );

/*******************************************************************************
 *
 *  Function Name : CovertfpGetOSDInputDimension
 *  Description   : This function is called to get STB resolution ( width and height)
 *                : based on the resolution FP data will be generated
 *
 *  Parameters    : IN :
 *                  buf_size_in -- size of input buffer allowed to be filled
 *                : OUT
                    buf_in --> buffer to be filled with dimension details
                    actual_data_len --> actual length of data filled
 *
 *
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS  CovertfpGetOSDInputDimension (NDS_BYTE* buf_in,int buf_size_in, int *actual_data_len)
{
    STATUS rc = NOT_OK;
    USHORT index_byte =0;

    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpGetOSDInputDimension", "ENTER CovertfpGetOSDInputDimension"));

    do
    {
        *actual_data_len=0;
        /* check if input buffer is enough to hold all the data
           TAG 1 Byte  + Length parameter  1 Byte + dimension */
        if(buf_size_in < (COV_FP_OSD_WIDTH_LENGTH + COV_FP_OSD_HEIGHT_LENGTH + 2))
        {
            break;
        }
        f_osd_width = 0;
        f_osd_height = 0;
        rc = GuiCovertFPGetOSDInputDimension (&f_osd_width, &f_osd_height);
        if( rc != ERR_DAVINCI_OK)
        {
            break;
        }
        buf_in[index_byte++]= T008_GRAPHICAL_LAYER_DIMENSION_TAG ;
        buf_in[index_byte++]= COV_FP_OSD_WIDTH_LENGTH + COV_FP_OSD_HEIGHT_LENGTH ;

        buf_in[index_byte++] = (UBYTE)((f_osd_width & 0xFF00) >> 8 );
        buf_in[index_byte++] = (UBYTE)(f_osd_width & 0x00FF ); /* for two bytes*/

        buf_in[index_byte++] = (UBYTE)((f_osd_height & 0xFF00) >> 8 );
        buf_in[index_byte++] = (UBYTE)(f_osd_height & 0x00FF ); /* for two bytes*/

        *actual_data_len = index_byte;
    }while(0);
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpGetOSDInputDimension", "EXIT CovertfpGetOSDInputDimension rc=%x",rc));
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : CovertfpParseInputBuffer
 *  Description   : This function parses all the tags for CFP. Loop trough the buffer.
 *                  Parse the input based on TAG. Jump to next Tag based on offset.
                    Once parsed length is equal to input length.
                    Stop parsing/break the loop.

 *  Parameters    : IN :
 *                  property_length --> length of the buffer to be parsed
                    property_buf -->Buffer to be parsed
 *                : OUT
                    fp_input_data --> Parsed data
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
static NDS_STATUS CovertfpParseInputBuffer(int property_length,unsigned char * property_buf,CovertfpInputData *fp_input_data)
{
    int bytes_processed = 0;
    COVERTFP_OFFSET offesetvalues = {0,0};
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpParseInputBuffer", "ENTER CovertfpParseInputBuffer"));
    while ( bytes_processed < property_length )
    {
        switch ( property_buf[bytes_processed])
        {
            case T008_FINGERPRINT_PRESENTATION_INFO_TAG:
            {
                CASM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CovertfpParseInputBuffer", "T008_FINGERPRINT_PRESENTATION_INFO_TAG present"));
                fp_input_data->input_tags.presentation_info_tag = TRUE;
                fp_input_data->revision_id = GetULongFromBigEndienDesc(&property_buf[COV_FP_REVISION_ID_OFFSET + bytes_processed]);
                fp_input_data->screen_width = GetUShortFromBigEndienDesc(&property_buf[COV_FP_SCREEN_DIMENSION_OFFSET + bytes_processed]);
                fp_input_data->screen_height = GetUShortFromBigEndienDesc(&property_buf[(COV_FP_SCREEN_DIMENSION_OFFSET + COV_FP_OSD_WIDTH_LENGTH) + bytes_processed]);
                break;
            }
            case T008_FINGERPRINT_REQUEST_TAG:
            {
                CASM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CovertfpParseInputBuffer","T008_FINGERPRINT_REQUEST_TAG present"));
                /* Client config to get the X and Y offset values to display the CovertFP*/
                Client_GetOffsetValuesForCovertFP(&offesetvalues);
                /* property Length not required*/
                /* property X-connection not in use */
                /* property duration - Time duration for which FP to be visble , it is in unit of 10msec
                   ex:1 means 10 milli sec , 3 = 30 millsec */
                fp_input_data->input_tags.request_tag = TRUE;
                fp_input_data->presentation_duration = property_buf[COV_FP_PRESENTATION_DURATION_OFFSET + bytes_processed];
                /* property bitmap_start_offset - Left start point or offset from left where Bitmap to be rendered */
                fp_input_data->bitmap_start_offset = offesetvalues.x_start;
                /* property inital_line_no - start line no from where bitmap to be shown in OSD */
                fp_input_data->inital_line_no = GetUShortFromBigEndienDesc(&property_buf[COV_FP_INITIAL_LINE_NO_OFFSET + bytes_processed]);
                fp_input_data->inital_line_no += offesetvalues.y_start;
                /* property no_of_repeat_lines - no of lines to repeat on OSD */
                fp_input_data->no_of_repeat_lines = property_buf[COV_FP_NO_OF_REPEAT_LINES_OFFSET + bytes_processed];
                /* property bitmap_data_length - length of the input bitmap data  */
                fp_input_data->bitmap_data_length = GetUShortFromBigEndienDesc(&property_buf[COV_FP_BITMAP_SIZE_OFFSET + bytes_processed]);
                /* property  bitmap data */
                fp_input_data->bitmap_data_ptr = &(property_buf[COV_FP_BITMAP_DATA_OFFSET + bytes_processed]);
                break;
            }
            default:
                CASM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CovertfpParseInputBuffer","UN SUPPORTED TAG present skip"));
                break;
        }
        bytes_processed = bytes_processed + GetUShortFromBigEndienDesc(&property_buf[bytes_processed + FINGERPRINT_TAG_BUFFER_LENGTH_OFFSET]);
        bytes_processed = bytes_processed + FINGERPRINT_TAG_AND_BUFFER_PARAM_LENGTH ;
    }
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE,"CovertfpParseInputBuffer", "EXIT CovertfpParseInputBuffer bytes_processed=%d",bytes_processed));
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : CovertfpProcessPresentationInfo
 *  Description   : This function process the parsed data for T008_FINGERPRINT_PRESENTATION_INFO_TAG
                    If width and height of current CFP is not in sync with current screen resolution, 
                          discard current CFP
                    If the current CFP revision id is same as cached/previous CFP revision-Id.
                          continue to display the cached CFP (this is for optimization).
                    If the current CFP revision id is differnt from cached/previous CFP revision-Id , then 
                        Discard the cached/previous CFP.
                    If the CFP data do not have T008_FINGERPRINT_PRESENTATION_INFO_TAG , then 
                         Discard the cached/previous CFP, since we cannot compare with previous CFP.
 *  Parameters    : IN
                    fp_input_data --> Parsed input data.
 *                : OUT
                    to_continue_process --> TRUE means , proceed to display current CFP.
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
static NDS_STATUS CovertfpProcessPresentationInfo(CovertfpInputData *fp_input_data ,USHORT *to_continue_process )
{
    STATUS rc = NOT_OK;
    BOOLEAN fp_destroy = FALSE;

    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpProcessPresentationInfo","ENTER CovertfpProcessPresentationInfo presentation_info_tag=%d ",fp_input_data->input_tags.presentation_info_tag));
    *to_continue_process = FALSE;
    do
    {
        if(fp_input_data->input_tags.presentation_info_tag)
        {
            /*If width and height of current CFP is not in sync with current screen resolution, discard current CFP*/
            if((fp_input_data->screen_width != f_osd_width) || (fp_input_data->screen_height!= f_osd_height))
            {
                CASM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CovertfpProcessPresentationInfo", "Invalid screen width or height w=%d h=%d",fp_input_data->screen_width,fp_input_data->screen_height));
                break;
            }
            /* If the current CFP revision id is same as cached/previous CFP revision-Id.
                    continue to display the cached CFP (this is for optimization) */
            if( f_revision_id == fp_input_data->revision_id)
            {
                rc = CovertfpSetRegionVisibility(TRUE);
                CASM_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CovertfpProcessPresentationInfo", "same revisionId CovertfpRender f_revision_id =%x revision_id=%x",f_revision_id,fp_input_data->revision_id));
                break;
            }
        }
        /* Destroy cached CFP if revision-id is not matching or presentation_info_tag is absent */
        fp_destroy = TRUE;
    }while(0);
    if(fp_destroy)
    {
        rc = CovertfpDestroy();
        if(rc == OK)
        {
            *to_continue_process = TRUE;
        }
        CASM_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CovertfpProcessPresentationInfo", "Destroy cached CFP , either revision-id mismatch or Tag is absent in current CFP"));
    }
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpProcessPresentationInfo", "EXIT CovertfpProcessPresentationInfo *to_continue_process =%x rc=%x",*to_continue_process,rc));
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : CovertfpProcessRequestInfo
 *  Description   : This function process the parsed data for T008_FINGERPRINT_REQUEST_TAG
                    Clips the data within boundary , decodes , create region , copy CFP to region
                    set visibility TRUE to show the region.
                    In case of error , destroy region if created.
 *  Parameters    : IN
                    fp_input_data --> Parsed input data.
 *                : OUT
                    NONE
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
static NDS_STATUS CovertfpProcessRequestInfo(CovertfpInputData *fp_input_data )
{
    STATUS rc = NOT_OK;
    USHORT fp_destroy = FALSE;
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE,"CovertfpProcessRequestInfo", "ENTER CovertfpProcessPresentationInfo "));
    do
    {
        if(fp_input_data->input_tags.request_tag)
        {
            /* Ignore the data which is out of screen boundary and copy the relavent data */
            rc = CovertfpClipInputToBoundary(fp_input_data);
            if(rc != OK)
            {
                break;
            }
            CASM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"CovertfpProcessRequestInfo", " bitmap_data_length=%d no_of_repeat_lines=%d inital_line_no=%d bitmap_start_offset=%d ", fp_input_data->bitmap_data_length,fp_input_data->no_of_repeat_lines,fp_input_data->inital_line_no,fp_input_data->bitmap_start_offset));
            /* Get memory to generate fp data */
            fp_input_data->fp_data_ptr = (UBYTE*)bitmap_decode_data ;
            CASM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CovertfpProcessRequestInfo", "bitmap_data_ptr=%p fp_data_ptr=%p",fp_input_data->bitmap_data_ptr ,fp_input_data->fp_data_ptr));
            rc = CovertfpDecodeToBuffer(fp_input_data);
            if(rc != OK)
            {
                CASM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CovertfpProcessRequestInfo", " CovertfpDecodeToBuffer failed rc=%d",rc));
                break;
            }
            rc = CovertfpCreateRegion(fp_input_data);
            if(rc != OK)
            {
                CASM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CovertfpProcessRequestInfo", " CovertfpCreateRegion failed rc=%d",rc));
                break;
            }
            rc = CovertfpCopyData(fp_input_data);
            if(rc != OK)
            {
                CASM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CovertfpProcessRequestInfo", " CovertfpCopyData failed rc=%d",rc));
                fp_destroy = TRUE;
                break;
            }
            rc = CovertfpSetRegionVisibility(TRUE);
            if(rc != OK)
            {
                CASM_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CovertfpProcessRequestInfo", " CovertfpCopyData failed rc=%d",rc));
                fp_destroy = TRUE;
                break;
            }
        }
        else
        {
            rc = NOT_OK;
        }
    }while(0);
    if(fp_destroy)
    {
        CovertfpDestroy();
    }
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpProcessRequestInfo", "EXIT CovertfpProcessPresentationInfo rc=%x",rc));
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : CovertfpRender
 *  Description   : This function is called to render FP.
                    Parse the CFP data , process the CFP data, render CFP.
                    On success update duration and revision id.
 *
 *  Parameters    : IN :
 *                  property_length --> length of the payload buffer
                    property_buf --> payload buffer with FP data
 *                : OUT

 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS  CovertfpRender (int property_length,unsigned char * property_buf)
{
    CovertfpInputData fp_input_data;
    STATUS rc = NOT_OK;
    USHORT to_continue_process = FALSE;

    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpRender", "ENTER CovertfpRender "));
    memset(&fp_input_data,0,sizeof(CovertfpInputData));
    do
    {
        rc = CovertfpParseInputBuffer(property_length,property_buf,&fp_input_data);
        if( rc != OK)
        {
            break;
        }
        rc = CovertfpProcessPresentationInfo(&fp_input_data ,&to_continue_process);
        if( to_continue_process == FALSE)
        {
            break;
        }
        rc = CovertfpProcessRequestInfo(&fp_input_data);
        if(rc == OK)
        {
            f_revision_id = fp_input_data.revision_id;
            f_presentation_duration = fp_input_data.presentation_duration;
        }
    }while(0);
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpRender", "EXIT CovertfpRender rc=%x",rc));
    return rc;
}
/*******************************************************************************
 *
 *  Function Name : CovertfpDecodeToBuffer
 *  Description   :
    This funtion parses all the bits of input bitmap data
    Coverts each bit to TRUE(4 Byte) color pixel.
    If the bit is set it will be inetrpreted as BLACK color
    If the bit is not set it will be inetrpreted as BLACK color
 *  Parameters    : IN :
 *                  fp_input_data --> FP input data
 *                : OUT - NONE
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
static NDS_STATUS CovertfpDecodeToBuffer(CovertfpInputData *fp_input_data)
{
    STATUS rc = OK;
    unsigned int *fp_data_start_ptr = NULL;
    USHORT line_count=0;
    USHORT bitmapDataCount = 0;
    BYTE bitCount = 0;
    USHORT pixelCount =0 ;
    USHORT no_of_line_count =0;

    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpDecodeToBuffer", "ENTER CovertfpDecodeToBuffer"));
    fp_data_start_ptr = fp_input_data->fp_data_ptr;
    bitCount = COV_FP_PIXELS_PER_BYTE - 1 ;
    for( pixelCount = 0 ; pixelCount < fp_input_data->bitmap_data_length_in_pixel; pixelCount++)
    {
        if( (fp_input_data->bitmap_data_ptr[bitmapDataCount] >> bitCount) & 0x01)
        {
            fp_data_start_ptr[pixelCount] = COV_FP_BLACK_COLOR_PIXEL_VALUE ; // BLACK color
        }
        else
        {
            fp_data_start_ptr[pixelCount] = COV_FP_WHITE_COLOR_PIXEL_VALUE; // White color
        }
        if(!bitCount)
        {
            bitmapDataCount++;
            bitCount = COV_FP_PIXELS_PER_BYTE - 1;
        }
        else
        {
            bitCount--;
        }
    }
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpDecodeToBuffer", "EXIT CovertfpDecodeToBuffer rc=%x",rc));
    return rc;
}


/*******************************************************************************
 *
 *  Function Name : CovertfpClipInputToBoundary
 *  Description   :
    Note:
    inital_line_no runs from 0 to (f_osd_height-1)
    no_of_repeat_lines runs from 1  to N
    bitmap_data , each bit represents one pixel
    offset can be in multiple of 8 or may not be
    1) If inital_line_no is outside screen , faile it
    2) If total lines to be rendered crosses screen , reduce no_of_repeat_lines to fit withing boundary
    3) If bimtap is more than a line , consider only one line data
    4) If offset from where bitmap to be copied in fp buffer + bimtap lenghth crosses f_osd_width , reduce bitmap
       to fit within f_osd_width
       Ex: bitmap_start_offset = 100 , bitmap_data_length = 160 ( 160*8 = 1280 pixels);
       totla bitmap to be copied will be 1180 pixels , since pixels are packed in bytes
       In above case 100 is not nultiple of 8 , bitmap_data_length will be rounded in multiple of 8
       and only 1176 will be copied , copying part of 1 byte will be tedious.
    Edge case:offset = 1275 , left out will be 5 pixel which cannot be rendered
    rendering is always possible in multiple of 8 pixels
 *  Parameters    : IN :
 *                 fp_input_data --> FP input data
 *                : OUT - NONE
 *
 *
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/

static NDS_STATUS CovertfpClipInputToBoundary(CovertfpInputData *fp_input_data)
{
    NDS_STATUS rc = OK;
    USHORT length_to_adjust = 0;

    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpClipInputToBoundary", "ENTER CovertfpClipInputToBoundary"));
    if (fp_input_data->inital_line_no >= f_osd_height )
    {
        return NOT_OK;
    }
    if (fp_input_data->bitmap_start_offset >= f_osd_width)
    {
        return NOT_OK;
    }
    if(!fp_input_data->bitmap_data_length)
    {
        return NOT_OK;
    }
    if(!fp_input_data->presentation_duration)
    {
        return NOT_OK;
    }
    if ( fp_input_data->inital_line_no + fp_input_data->no_of_repeat_lines >= f_osd_height )
    {
        fp_input_data->no_of_repeat_lines = ((f_osd_height-1) - fp_input_data->inital_line_no);
    }
    fp_input_data->bitmap_data_length_in_pixel = fp_input_data->bitmap_data_length * COV_FP_PIXELS_PER_BYTE;
    if((fp_input_data->bitmap_data_length_in_pixel + fp_input_data->bitmap_start_offset) > f_osd_width)
    {
        fp_input_data->bitmap_data_length_in_pixel = f_osd_width - fp_input_data->bitmap_start_offset ;
    }
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpClipInputToBoundary", "EXIT CovertfpClipInputToBoundary rc=%d",rc));
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : CovertfpCreateRegion
 *  Description   : Create FP region to render FP
 *  Parameters    : IN :
 *                  fp_input_data --> FP input data
 *                : OUT - NONE
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
static NDS_STATUS CovertfpCreateRegion(CovertfpInputData *fp_input_data)
{
    CovertFPObject fp_object = {0,0,0,0};
    NDS_STATUS rc = NOT_OK;

    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpCreateRegion", "ENTER CovertfpCreateRegion"));
    fp_object.dimension.width = fp_input_data->bitmap_data_length_in_pixel;
    fp_object.dimension.height = COV_FP_MINIMUM_LINES;

    fp_object.inputWindow.x = 0;
    fp_object.inputWindow.y = 0;
    fp_object.inputWindow.width = fp_input_data->bitmap_data_length_in_pixel;
    fp_object.inputWindow.height = COV_FP_MINIMUM_LINES;

    fp_object.outputWindow.x = 0 + fp_input_data->bitmap_start_offset;
    fp_object.outputWindow.y = fp_input_data->inital_line_no;
    fp_object.outputWindow.width = fp_input_data->bitmap_data_length_in_pixel;
    fp_object.outputWindow.height = COV_FP_MINIMUM_LINES + fp_input_data->no_of_repeat_lines;

    rc = GuiCovertFPCreateObject(&fp_object,&f_covertfp_tag);
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpCreateRegion", "EXIT CovertfpCreateRegion rc=%d",rc));
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : CovertfpSetRegionVisibility
 *  Description   : To set FP visiblity , accordily FP will be shown or hidden
 *  Parameters    : IN :
 *                  fp_input_data --> FP input data
 *                : OUT - NONE
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
static NDS_STATUS CovertfpSetRegionVisibility(BOOLEAN visibility)
{
    NDS_STATUS rc = NOT_OK;

    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpSetRegionVisibility", "ENTER CovertfpSetRegionVisibility visibility=%d",visibility));
    rc = GuiCovertFPSetVisibilty(f_covertfp_tag,visibility);
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpSetRegionVisibility","EXIT CovertfpSetRegionVisibility rc=%d",rc));
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : CovertfpSetRegionVisibility
 *  Description   : To copy FP data to FP buffer in Graphics
 *  Parameters    : IN :
 *                  fp_input_data --> FP input data
 *                : OUT - NONE
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
static NDS_STATUS CovertfpCopyData(CovertfpInputData *fp_input_data)
{
    NDS_STATUS rc = NOT_OK;
    DavinciBlitParam src;
    DavinciBitmap f_davinci_bitmap ;

    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpCopyData", "ENTER CovertfpCopyData"));
    src.x = 0;
    src.y = 0;
    src.width = fp_input_data->bitmap_data_length_in_pixel;
    src.height = COV_FP_MINIMUM_LINES;
    src.blitMode = BLITMODE_NO_TRANSPARENT;
    src.blitParam = 0;
    src.buffer_type = DAVINCI_BUFFER_TYPE_BITMAP;

    src.memory_buffer.bitmap = &f_davinci_bitmap;
    src.memory_buffer.bitmap->palette = NULL;
    src.memory_buffer.bitmap->width = fp_input_data->bitmap_data_length_in_pixel;
    src.memory_buffer.bitmap->height = COV_FP_MINIMUM_LINES ;
    src.memory_buffer.bitmap->bytes_per_pixel = COV_FP_BYTES_PER_PIXEL;
    src.memory_buffer.bitmap->pixelFormat = DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT;
    src.memory_buffer.bitmap->buffer = fp_input_data->fp_data_ptr;
    rc = GuiCovertFPCopyData(f_covertfp_tag ,&src);
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpCopyData", "EXIT CovertfpCopyData rc=%d",rc));
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : CovertfpClear
 *  Description   : To clear FP display
 *  Parameters    : IN :NONE
 *
 *                : OUT:NONE
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS CovertfpClear()
{
    NDS_STATUS rc = NOT_OK;
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpClear", "ENTER CovertfpClear"));
    rc = CovertfpSetRegionVisibility(FALSE);
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpClear", "EXIT CovertfpClear rc=%d",rc));
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : CovertfpDestroy
 *  Description   : To destroy FP region
 *  Parameters    : IN :NONE
 *
 *                : OUT:NONE
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS CovertfpDestroy()
{
    NDS_STATUS rc = OK;
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpDestroy", "ENTER CovertfpDestroyRegion"));
    if(f_covertfp_tag)
    {
        rc = GuiCovertFPDestroyObject(f_covertfp_tag);
        f_covertfp_tag = 0;
        f_revision_id = 0;
        f_presentation_duration = 0;
    }
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpDestroy", "EXIT CovertfpDestroyRegion rc=%d",rc));
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : CovertfpGetPresentationDuration
 *  Description   : To duration in unit of 10msec to show FP
 *  Parameters    : IN :NONE
 *
 *                : OUT:duration
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
USHORT CovertfpGetPresentationDuration(void)
{
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpGetPresentationDuration", "ENTER CovertfpGetPresentationDuration"));
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpGetPresentationDuration","EXIT CovertfpGetPresentationDuration f_presentation_duration=%d",f_presentation_duration));
    return f_presentation_duration;
}

/*******************************************************************************
 *
 *  Function Name : CovertfpInputResolutionUpdate
 *  Description   : To sync CFP resolution to App resolution
 *  Parameters    : IN :NONE
 *
 *                : OUT:Resolution updated or it is same
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS CovertfpInputResolutionUpdate(BOOLEAN *res_change)
{
    NDS_STATUS rc = NOT_OK;
    USHORT osd_width = 0;
    USHORT osd_height = 0;

    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpInputResolutionUpdate", "ENTER CovertfpInputResolutionUpdate"));
    rc = GuiCovertFPGetOSDInputDimension (&osd_width, &osd_height);
    *res_change = NOT_OK;
    if((rc == OK) && (osd_width != f_osd_width) && (osd_height != f_osd_height))
    {
        f_osd_width = osd_width;
        f_osd_height = osd_height;
        *res_change = OK;
        CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpInputResolutionUpdate", "CovertfpInputResolutionUpdate resolution changed "));
    }
    CASM_DBG((CORE_SEVERITY_LEVEL_API, INS_FILE_LINE, "CovertfpInputResolutionUpdate", "EXIT CovertfpInputResolutionUpdate rc=%d f_osd_width=%d f_osd_height=%d",rc,f_osd_width,f_osd_height));
    return rc;
}
