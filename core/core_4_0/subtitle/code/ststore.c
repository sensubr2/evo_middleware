/* File: ststore.c */
/****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  %qEnter Task/Module name:$
*  File Name           :  %-r%%-e%
*  Author              :  %qEnter Author / company:$
*  Originated          :  %date%ml2%dc2%ml6%dc3%mr3%date%ml5%dc3%mr2 %time
*
*  Description         :  ststore.c - Store Data Segments - These functions
*                      :  are the main entry point to the segment storage
*                      :  operation, and its initialisation.
*                      :  [see DVB 6.2 subtitling segment decoding].
*                      :
*
*
* Changes:-
*
* |DATE    |Modified By      |Mods and Reference
* ---------------------------------------------------------------------------
* |20/02/96|R L Morgan SSIL  |OBS005 ST_MEM memory map added.
* |21/02/96|R L Morgan SSIL  |OBS006 included HDIMoveReadPointer stub
* |16/03/96|K Weatherhead SSL|OBS7516 conditional comp- dummy FONT.
* |        |                 |new headers and packet definition.
* |21/03/96|K Weatherhead SSL|OBS7535 do not include I186L.h if ucos.h used.
* |21/03/96|K Weatherhead SSL|OBS7536 header file changes outside subtitles.
* |01/04/96|K Weatherhead SSL|OBS7548 remove segement storage buffer usage.
* |02/04/96|K Weatherhead SSL|OBS7538 correct items which create warnings.
* |09/04/96|K Weatherhead SSL|OBS7558 Allow repeated regions in the same page
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   BODENA  $$Date:   Jun 07 2000 09:49:34  $
*
****************************************************************************/

/* #define MTH_RUNNING */ /* this line needed when running with MTH / test_plan */

/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"

/* API includes */
#include "apitype.h"
#include "apigui.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "subevent.h"
#include "dfiltbuf.h"
#include "scrnman.h"
#include "coredbg.h"

/* Intramodule includes */
#include "stcnst.h"
#include "sttype.h"
#include "stadtcl.h"
#include "stadtob.h"
#include "stadtpg.h"
#include "stadtrg.h"
#include "ststoutl.h"
#include "subtitle.h"
#include "stadtdp.h"
#include "ststore.h"
#include "sdfbuff.h"
#include "sttimers.h"

#ifdef TRACE_OUTPUT
   /* MTH output file handle */
   extern FILE * test_results_file_handle;
#endif

#ifdef MTH_RUNNING
SUB_PL_SEGMENT_READY *DebugPayload; /* for common access to the payload by stubs.c */
#endif

#undef SUBTITLE_DIAGNOSTICS

#ifdef SUBTITLE_DIAGNOSTICS
#include <string.h>
#include "apigui.h"
#include "coregui.h"
#include "apiscrmn.h"
#include "hdidemux.h"

static void DisplaySubtitleDiagnostics( UBYTE new_seg_type, UBYTE *Pts, STATUS error_status );

extern const FONT starf20_font;

#define GENERIC_SEG_DETECTED (UBYTE)(0)
#define PAGE_SEG_DETECTED    (UBYTE)(1)
#define REGION_SEG_DETECTED  (UBYTE)(2)
#define CLUT_SEG_DETECTED    (UBYTE)(4)
#define OBJECT_SEG_DETECTED  (UBYTE)(8)

static const OSDYUVCOLOUR diagnostics_palette[16] = {
    {0x00,0x00,0x00,0xFF}, {0x90,0x80,0x80,0xD0}, {0x00,0x80,0x80,0xFF}, {0xA0,0x60,0x40,0xFF},
    {0xA0,0x90,0x40,0xFF}, {0xB0,0x80,0x80,0xFF}, {0x40,0x80,0x80,0xFF}, {0x80,0x80,0x80,0xFF},
    {0x10,0x80,0x80,0xFF}, {0x80,0x80,0x80,0xFF}, {0x19,0xA5,0x82,0xFF}, {0x90,0x80,0xA0,0xFF},
    {0x50,0x60,0xF0,0xFF}, {0x90,0x30,0x20,0xFF}, {0xD0,0x10,0x90,0xFF}, {0x20,0xE0,0x70,0xFF} };

    static const OSDAREA osd_area = { 4, 4, 704, 100, diagnostics_palette, SIXTEEN_COLOURS };
    static const TEXTFORMAT textformat   = { 1, 2, 1, 2, &starf20_font, 24, SF_1_1, JFY_LEFT };

#endif

/* Macro to get address. mode and data from triplet value */
#define TXT_GET_ADDRESS(triplet)    (UBYTE)(triplet & 0x3F)
#define TXT_GET_MODE(triplet)       (UBYTE)((triplet >> 6) & 0x1F)
#define TXT_GET_DATA(triplet)       (UBYTE)((triplet >> 11 ) & 0x7F)

/* Externs */
extern SUB_FILTER_BUFFER sdf_buffer;
extern UBYTE Hamming8_4[];


/* Teletext Subtitle variables */
static USHORT f_ttxt_page_size;
static USHORT f_ttxt_page_y;
static USHORT f_ttxt_page_height;
static UBYTE  f_ttxt_total_pkt_count;
static AREA_TAG f_pg_area_tag = NULL_AREA_TAG;

/* Teletext triplet of X26 packet */
TELETEXT_TRIPLET g_teletext_triplet[TXT_MAX_TRIPLET_COUNT];

/****************************************************************************
 *
 * Function Name: ststinit
 *
 * Description: subtitles store initialisation, code called once only on
 *              task startup.
 *
 * Parameters: none
 *
 * Changes: all global tag lists gl_******
 *
 * Returns: none
 *
 ***************************************************************************/

void StInit(void)
{
   #ifdef MTH_RUNNING
   USHORT  x = 0xff;
   FONT    *rubbishfont;
   #endif

   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"StInit\n");
   #endif

   /* initialise the global page pointer */

   /* initialise the global region pointers */

   /* initialise the global CLUT pointers */

   /* initialise the global object pointers */

   #ifdef MTH_RUNNING
   rubbishfont = (FONT*)x;
   APISetSubtitleFont(rubbishfont);
   #endif
}

/****************************************************************************
 *
 * Function Name: StoreSegment
 *
 * Description: Store Data Segments - These functions are used by the segment
 *              storage operation. [see DVB 6.2 subtitling segment decoding].
 *
 * Parameters:  entry point is a stimulus that a stream has arrived relating
 *              to a page_id that is required on display.
 *
 * Changes: None
 *
 * Returns:
 *
 ***************************************************************************/

STATUS StoreSegment(SUB_PL_SEGMENT_READY *payload)
{
   STATUS         status = OK;
   SEGMENT_LENGTH segment_size = 0;
   UBYTE          *PTStimeout;/*remember this is five bytes long*/

   #ifdef SUBTITLE_DIAGNOSTICS
   DisplaySubtitleDiagnostics( GENERIC_SEG_DETECTED, NULL, OK );
   #endif

   #ifdef MTH_RUNNING
   /* for common access to the payload by stubs.c */
   DebugPayload = payload; /* copy address to global variable */
   #endif

   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"StoreSegment\n");
   #endif

   /* Ignore object segments - this will cause the buffer to stop sending segment ready messages */
   if (payload->segment_type == GD_OBJECT_SEGMENT)
   {

        DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "StoreSegment", "GD_OBJECT_SEGMENT"));

#ifdef SUBTITLE_DIAGNOSTICS
            DisplaySubtitleDiagnostics( OBJECT_SEG_DETECTED, NULL, OK );
#endif
      return(status);
   }

   PTStimeout = (UBYTE *)(payload->PTS_value);
   /* segment length is derived from the data retrieved */
   /* from the coded data buffer, not from the payload  */

   /* copy segment into segment sorage buffer */
   status = CopySegmentToBuffer(&segment_size);

   if (status == OK)
   {
      switch (payload->segment_type)
      {

         case GD_DISPLAY_SEGMENT :
            DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "StoreSegment", "GD_DISPLAY_SEGMENT"));

            status = StoreDisplayData();
            break;

         case GD_PAGE_SEGMENT :

            DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "StoreSegment", "GD_PAGE_SEGMENT"));

            status = StorePageData(PTStimeout);

            CopyDisplaySegmentInfo();
#ifdef SUBTITLE_DIAGNOSTICS
            DisplaySubtitleDiagnostics( PAGE_SEG_DETECTED, PTStimeout, status );
#endif
            break;

         case GD_REGION_SEGMENT :

            DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "StoreSegment", "GD_REGION_SEGMENT"));

            status = StoreRegionData();
#ifdef SUBTITLE_DIAGNOSTICS
            DisplaySubtitleDiagnostics( REGION_SEG_DETECTED, NULL, status );
#endif
            break;

         case GD_CLUT_SEGMENT :

            DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "StoreSegment", "GD_CLUT_SEGMENT"));

            status = StoreCLUTData();
#ifdef SUBTITLE_DIAGNOSTICS
            DisplaySubtitleDiagnostics( CLUT_SEG_DETECTED, NULL, status );
#endif
            break;

         default :
            break;
      }
   }

   /* tell SDF that the buffer is free to be used again */
   TransferredSubtlDataOut(SUBTITLE_READ_INDEX_IDENTIFIER, segment_size);

   return status;
}

/****************************************************************************
 *
 * Function Name: CopySegmentToBuffer
 *
 * Description:
 *
 * raw data will be decoded using the stream_extract routines etc.
 *
 * The data is stored in a cyclical buffer. An HDI call is
 * made to retrieve the pointers to data blocks and their sizes
 *
 *                     CODED DATA BUFFER
 *                         ----------
 *      overflow_pointer ->|DATA    |
 *     overflow_length = 4 |DATA    |
 *                         |DATA    |
 *                         |DATA    |
 *                         |        |
 *                         |        |
 *                         |        |
 *                         |        |
 *                         |        |
 *                         |        |
 *    start_of_data_block->|DATA    |
 *   data_block_length = 3 |DATA    |
 *                         |DATA    |
 *                         ----------
 *
 *
 * Parameters: segment_size
 *
 * Changes: raw_data_pointers
 *
 * Returns: OK
 *          ERROR
 *
 ***************************************************************************/

STATUS CopySegmentToBuffer(SEGMENT_LENGTH *segment_size)
{
   STATUS status = OK;
   PACKET_TRANSFER_PARAMS destination = {NULL,0,NULL,0};

   #ifdef TRACE_OUTPUT
   fprintf(test_results_file_handle,"CopySegmentToBuffer\n");
   #endif

   *segment_size = RequestSubtlTransferOut(&destination);

   if (destination.main_transfer_size == 0)
      status = ERROR;
   else
   {
      StreamInitialise(destination.write_p,
                       destination.main_transfer_size,
                       destination.buffer_start_p,
                       *segment_size);
   }
   DVB_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "CopySegmentToBuffer", "status[%d]", status));
   return status;
}


/****************************************************************************
 *
 * Function Name:    StoreTtxtPacket ()
 *
 * Description:
 *
 *
 *
 * Parameters:    SUB_PL_TTXT_PAGE_READY *payload
 *
 * Changes:
 *
 * Returns:
 *
 ***************************************************************************/
STATUS StoreTtxtPacket (SUB_PL_TTXT_PAGE_READY *payload)
{
    STATUS status = OK;
    UBYTE *PTStimeout;    /*remember this is five bytes long*/
    USHORT ttxt_pg_size;

    PTStimeout = (UBYTE *)(payload->PTS_value);

    TTXT_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"StoreTtxtPacket", "..."));

    /* copy packet from SDF buffer into Ttxt packet buffer*/
    status = CopyTtxtPacketToBuffer(&ttxt_pg_size);
    if (status == OK)
    {
        /* Read the packet Number */
        /* set timers so that the page will timeout */
        status = STSetTtxtTimer(PTStimeout);

        if(status == OK)
        {
            status = PGSetTtxtPageSize(ttxt_pg_size);
            if( ttxt_pg_size > TTXT_PACKET_LENGTH)
            {
                  SDF_Lock();
              SubfiltbufTtxtPageCordinate((DATA_FILTER_BUFFER *)&sdf_buffer);
                  SDF_UnLock();
            }
        }
    }

    return status;
}


/****************************************************************************
 *
 * Function Name:    CopyTtxtPacketToBuffer ()
 *
 * Description:
 *
 *
 *
 * Parameters:    USHORT *ttxt_pg_size
 *
 * Changes:
 *
 * Returns:
 *
 ***************************************************************************/
STATUS CopyTtxtPacketToBuffer (USHORT *ttxt_pg_size)
{
    STATUS status = OK;
    USHORT byte_transfer;
    PACKET_TRANSFER_PARAMS destination = {NULL,0,NULL,0};

#ifdef TRACE_OUTPUT
    fprintf(test_results_file_handle,"CopySegmentToBuffer\n");
#endif

    byte_transfer    = RequestTtxtTransferOut(&destination);

    SDF_Lock();
    *ttxt_pg_size = DfiltbufTtxtPageLength((DATA_FILTER_BUFFER *)&sdf_buffer);
    SDF_UnLock();

    TTXT_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,"CopyTtxtPacketToBuffer", "..: ttxt_pg_size: %d", *ttxt_pg_size));

    if(destination.main_transfer_size == 0)
    {
        status = ERROR;
    }
    else
    {
        StreamInitialise (destination.write_p,
                                    destination.main_transfer_size,
                                    destination.buffer_start_p,
                                    byte_transfer);
    }

    return status;
}


/****************************************************************************
 *
 * Function Name:    ParseTtxtPacketNumber ()
 *
 * Description:
 *
 *
 *
 * Parameters:    UBYTE  *ttxt_Packet_No
 *
 * Changes:
 *
 * Returns:
 *
 ***************************************************************************/
STATUS ParseTtxtPacketNumber(UBYTE  *ttxt_Packet_No)
{
    STATUS status = OK;
    UBYTE data;
    UBYTE line_offset;
    UBYTE framing_code;
    UBYTE PacktAddr1 = 0;
    UBYTE PacktAddr2 = 0;
    UBYTE mag_no;
    UBYTE page_no_units;
    UBYTE page_no_tens;
    UBYTE page_no;
    UBYTE i;
    UBYTE triplet_data[3];
    ULONG triplet_value;

    if ( StreamNotExhausted() )
    {
        StreamExtract08 (8, &line_offset);            /* 1 */
        StreamExtract08 (8, &framing_code);        /* 2 */

        /* Get mag_noand packet_no */
        StreamExtract08 (8, &data);                /* 3 Magazine Number */
        PacktAddr1 = Hamming8_4[data];

        StreamExtract08 (8, &data);                /* 4 Packet Number */
        PacktAddr2 = Hamming8_4[data];

        *ttxt_Packet_No = ((PacktAddr1 >> 3) |(PacktAddr2 << 1));
        TTXT_SUB_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "ParseTtxtPacketNumber",
            "Parser got packet number: %lu", *ttxt_Packet_No));

        mag_no = (PacktAddr1 & TTXT_SUB_MAGAZINE_MASK);

        if ( *ttxt_Packet_No == 0)
        {
            /* get page_no */
            StreamExtract08( 8, &data);            /* 5 Page Number Units */
            page_no_units = Hamming8_4[data];
            StreamExtract08( 8, &data);            /* 6 Page Number Tens */
            page_no_tens = Hamming8_4[data];

            page_no = (page_no_units |(page_no_tens << 4));
        }
        else if (*ttxt_Packet_No == TXT_PACKET_26)
        {
            StreamExtract08( 8, &data);            /* 5 DC skip */

            /* Reading all the triplets of X26 */
            for (i = 0; i < TXT_MAX_TRIPLET_COUNT; i++)
            {
                StreamExtract08(8, &triplet_data[0]);
                StreamExtract08(8, &triplet_data[1]);
                StreamExtract08(8, &triplet_data[2]);
                triplet_value = GetDataHamming24_18((UBYTE*)&triplet_data[0]);

                g_teletext_triplet[i].address = TXT_GET_ADDRESS(triplet_value);
                g_teletext_triplet[i].mode    = TXT_GET_MODE(triplet_value);
                g_teletext_triplet[i].data    = TXT_GET_DATA(triplet_value);

                TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ParseTtxtPacketNumber",
                    "Triplet [%d] = 0x%02X 0x%02X 0x%02X, Converted Value: 0x%X, Address: 0x%X, Mode: 0x%X, Data: 0x%X",
                        i, triplet_data[0], triplet_data[1], triplet_data[2], triplet_value,
                        g_teletext_triplet[i].address, g_teletext_triplet[i].mode, g_teletext_triplet[i].data));
            }
        }
    }
    else
    {
        status = EST_BIT_STREAM_END;
    }

    return status;
}


/****************************************************************************
 *
 * Function Name:    ParseExtraHeader ()
 *
 * Description:
 *
 *
 *
 * Parameters:    UBYTE *suppress_header
 *
 * Changes:
 *
 * Returns:
 *
 ***************************************************************************/
STATUS ParseExtraHeader (UBYTE *suppress_header)
{
    STATUS status = OK;
    UBYTE data1;
    UBYTE hdr_byte12;
    UBYTE    national_option;
    UBYTE C4_byte8;
    UBYTE erase_page;
    UBYTE update_indicator;
    UBYTE interrupted_sequence;
    UBYTE inhibit_display;
    UBYTE magazine_serial;
    UBYTE C5_C6_byte10;
    UBYTE news_flash;
    UBYTE subtitle;

    if ( StreamNotExhausted() )
    {
        StreamExtract08 (8, &data1);    /* 7 Subcode S1 */

        StreamExtract08 (8, &data1);    /* 8 Subcode S2 + C4(bit 8 Erase Page) */
        C4_byte8 = Hamming8_4[data1];
        erase_page = ((C4_byte8 >> 7) & 0x01);

        /*StreamExtract16 (16, &data);*/
        StreamExtract08 (8, &data1);    /* 9 Subcode S3 */

        StreamExtract08 (8, &data1);    /* 10 Subcode S4 + C5(bit 6 Newsflash), C6(bit 8 Subtitle) */
        C5_C6_byte10 = Hamming8_4[data1];
        news_flash = ((C5_C6_byte10 >> 5) & 0x01);
        subtitle = ((C5_C6_byte10 >> 7) & 0x01);

        StreamExtract08 (8, &data1);    /* 11 Control Bits C7(bit 2 Suppress Header) C8(bit 4 Update Indicator) C9(bit 6 Interrupted Sequence)- C10(bit 8 Inhibit Display) */
        hdr_byte12 = Hamming8_4[data1];
        *suppress_header = ((hdr_byte12 >> 1) & 0x01);
        update_indicator = ((hdr_byte12 >> 3) & 0x01);
        interrupted_sequence = ((hdr_byte12 >> 5) & 0x01);
        inhibit_display = ((hdr_byte12 >> 7) & 0x01);

        StreamExtract08( 8, &data1);    /* 12 Control Bits C11(bit 2 Magazine Serial) C12 - C14(bits 4 6 8 reptly, National Option Character Subset) */
        national_option = Hamming8_4[data1];
        /* 1st bit after hamming decoding
         * indicates type of transmission
         */
        magazine_serial = ((national_option) & 0x01);

        TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseExtraHeader",
            "CONTROL BITS:: era_pg: %d new_flash: %d Subtitle: %d sup_hed: %d",
                erase_page, news_flash, subtitle, *suppress_header));
        TTXT_SUB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseExtraHeader",
            "CONTROL BITS:: up_ind: %d int_seq: %d inh_dis: %d mag_ser: %d",
                update_indicator, interrupted_sequence, inhibit_display, magazine_serial));
    }
    else
    {
        status = EST_BIT_STREAM_END;
    }

    return status;
}


/****************************************************************************
 *
 * Function Name:    PGSetTtxtPageSize ()
 *
 * Description:
 *
 *
 *
 * Parameters:    USHORT ttxt_pg_size
 *
 * Changes:
 *
 * Returns:
 *
 ***************************************************************************/
 STATUS PGSetTtxtPageSize(USHORT ttxt_pg_size)
{
    STATUS status = OK;
    f_ttxt_page_size = ttxt_pg_size;
    return status;
}


/****************************************************************************
 *
 * Function Name:    PGGetTtxtPageSize ()
 *
 * Description:
 *
 *
 *
 * Parameters:    USHORT ttxt_pg_size
 *
 * Changes:
 *
 * Returns:
 *
 ***************************************************************************/
STATUS PGGetTtxtPageSize(USHORT *ttxt_pg_size)
{
    STATUS status = OK;
    *ttxt_pg_size = f_ttxt_page_size;
    return status;
}

/* ULive01461000 */
/****************************************************************************
 *
 * Function Name:    PGGetTtxtPageCordinate ()
 *
 * Description:
 * Parameters:    USHORT Page_Y ,USHORT Page_Height
 *
 * Changes:
 *
 * Returns:
 *
 ***************************************************************************/
STATUS PGGetTtxtPageCordinate(USHORT *Page_Y,USHORT *Page_Height)
{
    STATUS status  = OK;
    *Page_Y        =  f_ttxt_page_y;
    *Page_Height   = f_ttxt_page_height;
    return status;
}

/* ULive01461000 */
/****************************************************************************
 *
 * Function Name: PGGetTtxtPagePacketCount ()
 *
 * Description  : This will give the count of the displayble packets in the page.
 * Parameters   : UBYTE *displayable_pkt_count
 *
 * Changes      :
 *
 * Returns      : OK
 *
 ***************************************************************************/
STATUS PGGetTtxtPagePacketCount(UBYTE *displayable_pkt_count)
{
    STATUS status             = OK;
    *displayable_pkt_count    = f_ttxt_total_pkt_count;
    return status;
}

/****************************************************************************
 *
 * Function Name:    PGGetTtxtPageCordinate ()
 *
 * Description:
 * Parameters:    USHORT ttxt_Page_x ,USHORT f_ttxt_page_height
 *
 * Changes:
 *
 * Returns:
 *
 ***************************************************************************/
STATUS PGSetTtxtPageCordinate(USHORT Page_Y,USHORT Page_Height,UBYTE total_pkt_count)
{
    STATUS status = OK;
    f_ttxt_page_y     = Page_Y;
    f_ttxt_page_height = Page_Height ;
    f_ttxt_total_pkt_count= total_pkt_count;
    return status;
}


/****************************************************************************
 *
 * Function Name:    PGSetTtxtRegionAreaTag ()
 *
 * Description:
 *
 *
 *
 * Parameters:    AREA_TAG* area_tag
 *
 * Changes:
 *
 * Returns:
 *
 ***************************************************************************/
STATUS PGSetTtxtRegionAreaTag(AREA_TAG area_tag)
{
    STATUS status = OK;
    f_pg_area_tag = area_tag;
    return status;
}


/****************************************************************************
 *
 * Function Name:    PGGetTtxtRegionAreaTag ()
 *
 * Description:
 *
 *
 *
 * Parameters:    AREA_TAG* area_tag
 *
 * Changes:
 *
 * Returns:
 *
 ***************************************************************************/
STATUS PGGetTtxtRegionAreaTag(AREA_TAG* area_tag)
{
    STATUS   status = OK;
    *area_tag  = f_pg_area_tag;
    return status;
}

/***************************************************************************/
#ifdef SUBTITLE_DIAGNOSTICS
static void DisplaySubtitleDiagnostics( UBYTE new_seg_type, UBYTE *Pts, STATUS error_status )
{
    static UBYTE segs_detected = 0;
    static BOOLEAN region_already_booked = FALSE;
    static char diag_string[70];
    STATUS status;

    BOOLEAN draw_second_line = FALSE;

    PCR PCR_struc;
    UBYTE *Pcr = PCR_struc.pcr_value;

    static TAG area_tag;

    /* Book the OSD area if we have not already done so */
    if ( region_already_booked == FALSE )
    {
        status = RequestOSDArea(&osd_area, &area_tag);
        if(status == OK)
        {
            APIClearArea( area_tag, 1 );
            ShowArea( area_tag, TRUE );
            region_already_booked = TRUE;
        }
    }

    if ( new_seg_type == PAGE_SEG_DETECTED )
    {
        /* Reset the display on arrival of new subtitle page */
        segs_detected = PAGE_SEG_DETECTED;
        APIClearArea( area_tag, 1 );
    }

    /* Check that we have not already received all types of segments */
    if ( segs_detected < (PAGE_SEG_DETECTED | REGION_SEG_DETECTED | CLUT_SEG_DETECTED | OBJECT_SEG_DETECTED) )
    {
        segs_detected |= new_seg_type;

        strcpy( diag_string, "Segments: ");

        if ( segs_detected & PAGE_SEG_DETECTED )
        {
            (void) HDIGetPcr( &PCR_struc );

            strcat( diag_string, "Page " );
        }
        if ( segs_detected & REGION_SEG_DETECTED )
        {
            strcat( diag_string, "Reg " );
        }
        if ( segs_detected & CLUT_SEG_DETECTED )
        {
            strcat( diag_string, "CLUT " );
        }
        if ( segs_detected & OBJECT_SEG_DETECTED )
        {
            strcat( diag_string, "Obj" );
        }
        GuiDrawText(area_tag, 60, 30, 600, 35, (UBYTE *)diag_string, &textformat);
    }

    /* Draw the PTS and error status on the 2nd line */
    if( (new_seg_type == PAGE_SEG_DETECTED) && (Pts != NULL) )
    {
        draw_second_line = TRUE;
        sprintf( diag_string, "PTS: %02X %02X %02X %02X %02X   PCR: %02X %02X %02X %02X %02X ",
                            Pts[4], Pts[3], Pts[2], Pts[1], Pts[0],
                            Pcr[4], Pcr[3], Pcr[2], Pcr[1], Pcr[0]
                            );
    }
    if ( (error_status != OK ) && ( error_status != EST_BIT_STREAM_END) )    /* bitstream end comes through by accident sometimes */
    {
        draw_second_line = TRUE;

        switch ( error_status )
        {
            case PTS_ALREADY_EXPIRED :
                strcat(diag_string, " - PTS late");
                break;

            default :
                sprintf(diag_string, "Error code : %u    ", error_status);
                break;
        }
    }
    if( draw_second_line == TRUE )
    {
        GuiDrawText(area_tag, 60, 60, 500, 34, (UBYTE *)diag_string, &textformat);
    }
    /* Above used instead of APIDrawText, takes out a layer of call stack */
}
#endif
