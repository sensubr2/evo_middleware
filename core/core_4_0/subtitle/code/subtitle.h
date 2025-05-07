/* subtitle.h */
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
*  Description         :  subtitle.h
*                      :
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   muralitharans  $$Date:   Apr 29 2005 19:38:08  $
*
****************************************************************************/

#ifndef SUBTITLE_INCLUDED
#define SUBTITLE_INCLUDED

#define PAGE_SEGMENT_TYPE       (0x10)
#define REGION_SEGMENT_TYPE     (0x11)
#define CLUT_SEGMENT_TYPE       (0x12)
#define OBJECT_SEGMENT_TYPE     (0x13)
/* Added for HD subtitle support */
#define DISPLAY_SEGMENT_TYPE    (0x14)
#define EOD_SEGMENT_TYPE        (0x80)

/* FIFO PTS buffer exceptions */
#define PTS_BUFFER_OVERFLOW     (2)
#define NO_PTS_IN_BUFFER        (3)

/* Timer exceptions */
#define PTS_ALREADY_EXPIRED     (4)

/* Max number of PTSs from dfilt ISR which can be stored */
/* CQ462163: [DBS PDL]VOD asset has burst of data pumping into the PTS buffer.
    When the PTS buffer is full with the existing data, the newer data is discarded;
    The increase in size helps through this scenario. */
#define MAX_ITEMS_IN_PTS_BUFFER (100)

/* Teletext packet number */
#define TXT_PACKET_25           (25)
#define TXT_PACKET_26           (26)
#define TXT_PACKET_INVALID      (0xFF)

/* Max number of teletext triplet present in X26 packet */
#define TXT_MAX_TRIPLET_COUNT   (13)

/* Invalid mode, address and data for teletext triplet of X26 */
#define TXT_TRIPLET_INVALID_ADDRESS (0x3F)
#define TXT_TRIPLET_INVALID_MODE    (0x1F)
#define TXT_TRIPLET_INVALID_DATA    (0)

/* Row select triplete mode value */
#define TXT_TRIPLET_ROW_SELECT      (4)

#define SUBTITLE_READ_INDEX_IDENTIFIER (0xffffffff)

void SubtitleTask (void *data);

typedef UBYTE PTS_VALUE[5];

typedef struct
{
    UBYTE read_ptr;
    UBYTE write_ptr;
    UBYTE items_in_buffer;
    PTS_VALUE *data;
}PTS_FIFO_BUFFER;

extern BOOLEAN first_page_acquired;

void ResetStoreStatus (void);

/* Teletext Subtitle */
void ResetTtxtStoreStatus (void);

ULONG GetDataHamming24_18( const UBYTE* p );

#ifdef ENABLE_SCTE_SUBTITLES
UBYTE* SCTE_DISP_GetBuffer ( ULONG size );

#endif

#endif /* not defined SUBTITLE_INCLUDED */

