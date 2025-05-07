#ifndef _CAPPRES_MAGAZINE_DRV_H__
#define _CAPPRES_MAGAZINE_DRV_H__

#ifndef MH_CORE_4_0_TTXT
#include <stdint.h>
#include <system_common.h>
#include <stdbool.h>
#include <systemutil_rbtree.h>

#include "cappres_event_buffer.h"
#include "CWB_friend.h"
#include "CWB_array.h"
#include "LongLong.h"
#include "capproc_deliver.h"
#include "systemalarm.h"
#else
#include "system_common.h"
#include "systemutil_rbtree.h"
#include "cwb_friend.h"
#include "cwb_array.h"
#include "longlong.h"
#endif


/*for subtitle pages which delays are greater than CAPPRES_MAG_DRIVER_MAX_DELAY
no processing is done; the page is simply ignored*/
#define   CAPPRES_MAG_DRIVER_MAX_DELAY    20000  /*20s*/
#define   HIGHEST_DISPLAYABLE_SUB_PAGE    (0X1FF9)

#define CAPPRES_INVALID_MAGAZINE        (15)
#define  NB_MAXIMUM_REQUEST     40

#define  DRIVER_PAGE_PACKET(d,n)  ((d)->bytes + (n)*40)
#define  DRIVER_PAGE_BYTE(d,n,o)  (DRIVER_PAGE_PACKET(d,n) + (o)-6)

#define PAGE          0
#define PACKET_0      1
#define PACKET_8_30   2

/*Teletext Driver request*/
typedef struct CAPPRES_TTX_Request_Tag
{
  int32_t     type;
  int32_t     pageNbr;
  int32_t     magNbr;
  int32_t     requestTag;
  uint32_t    key;
} *CAPPRES_TTX_Request;

typedef enum
{
  CAPPRES_MAG_NEW_PACKET,
  CAPPRES_MAG_NEW_PAGE,
  CAPPRES_MAG_EVENT_SET_ALARM,
  CAPPRES_MAG_EVENT_CANCEL_ALARM,
  CAPPRES_MAG_EVENT_BLINK_PAGE,
  CAPPRES_MAG_EVENT_SUB_ALARM_CANCEL,
  CAPPRES_MAG_EVENT_SUB_ALARM_SET,
  CAPPRES_MAG_EVENT_SUB_DISPLAY,
  CAPPRES_MAG_EVENT_TIMEOUT_SUB_CLEAR,
  CAPPRES_MAG_EVENT_TIMEOUT_SUB_ALARM_SET,
  CAPPRES_MAG_EVENT_TIMEOUT_SUB_ALARM_CANCEL
}CAPPRES_DRIVER_EventType;

#define TIMEOUT_SUB_PAGE    10000
#define DISPLAY_DELAY       0
/******************************************************************************/
/******************************************************************************/
/******************************************************************************/
/******************************************************************************/
/* Types for Teletext driver */

/* --- header --- */
typedef struct
{
  uint8_t   magazine_number;
  uint8_t   page_number;
  uint8_t   hex_page_number;
  uint16_t  page_subcode;
  uint16_t  control_flags;
  char      header_data[32];

} CAPPRES_TTX_header;

/* --- paquet X/26 --- */
typedef struct
{
  uint8_t address;
  uint8_t mode;
  uint8_t data;

} CAPPRES_TTX_Data26;

typedef struct
{
  CAPPRES_TTX_Data26 data[16][13];

} CAPPRES_TTX_Packet26;

/* --- paquet X/27 --- */
typedef struct
{
  uint8_t   relative_magazine_number;
  uint8_t   page_number;
  uint16_t  page_subcode;

} CAPPRES_TTX_Packet27_0;

typedef struct
{
  uint8_t   link_function;
  uint8_t   page_validity;
  uint8_t   relative_magazine_number;
  uint8_t   page_number;
  uint16_t  page_subcode_flags;

} CAPPRES_TTX_Packet27_4;

typedef struct
{
  uint8_t designation_code;

  union {

      /* designation code [0000-0011] */
       CAPPRES_TTX_Packet27_0  packet27_0;

      /* designation code [0100-0111] */
      CAPPRES_TTX_Packet27_4   packet27_4;

  } data[6];

  uint8_t link_control;

} CAPPRES_TTX_Packet27;

/* --- paquet X/28 --- */
typedef struct
{

  uint8_t red;
  uint8_t green;
  uint8_t blue;

} CAPPRES_TTX_Colour_Map;

typedef struct
{
  uint8_t                   default_G0_G2;
  uint8_t                   second_G0;
  uint8_t                   left_side_panel;
  uint8_t                   right_side_panel;
  uint8_t                   side_panel_status_flag;
  uint8_t                   number_of_columns;
  CAPPRES_TTX_Colour_Map    colour_map[16];
  uint8_t                   default_screen_colour;
  uint8_t                   default_row_colour;
  uint8_t                   black_background;
  uint8_t                   colour_table;

} CAPPRES_TTX_basic_level1;

typedef struct
{
  bool    valid_packet;
  uint8_t page_function;
  uint8_t page_coding;
  union
  {
   CAPPRES_TTX_basic_level1      tltxt_page;
   uint8_t                      data[36];
  } data;

} CAPPRES_TTX_Packet28_0;

typedef struct
{
  uint8_t G0_table;
  uint8_t G1_table;
  uint8_t dclut4_1[4];
  uint8_t dclut4_2[4];
  uint8_t dclut16_1[16];
  uint8_t dclut16_2[16];

} CAPPRES_TTX_Packet28_1;

typedef struct
{
  uint8_t page_function;
  uint8_t page_coding;
  uint8_t DRCS_downloading_mode[48];

} CAPPRES_TTX_Packet28_3;

typedef struct
{
  uint8_t designation_code;

  union
  {
    CAPPRES_TTX_Packet28_0 packet28_0; /* designation code = 0000 */
    CAPPRES_TTX_Packet28_1 packet28_1; /* designation code = 0001 */
    CAPPRES_TTX_Packet28_3 packet28_3; /* designation code = 0011 */
  } packet_type;

} CAPPRES_TTX_Packet28;

/* --- paquet X/29 --- */
typedef struct
{
  bool                        valid_packet;
  uint8_t                     packet_function;
  CAPPRES_TTX_basic_level1    tltxt_page;

} CAPPRES_TTX_Packet29_0;

typedef struct
{
  uint8_t designation_code;
  union
  {
   CAPPRES_TTX_Packet29_0  packet29_0;
   CAPPRES_TTX_Packet28_1  packet29_1;
  } packet_type;
} CAPPRES_TTX_Packet29;


/* --- page teletexte complete  --- */
typedef struct CAPPRES_TTX_page_Tag
{
  CAPPRES_TTX_header      header;
  uint32_t                line_mask;
  char                    line [25][40];
  CAPPRES_TTX_Packet26    p26;
  CAPPRES_TTX_Packet27    p27;
  CAPPRES_TTX_Packet28    p28;
  CAPPRES_TTX_Packet29    p29;
/*CQ 788217 - Half page teletext is displayed when invoked from STB side*/
/*Each bit of the member 'page_filled_status' will hold the status of the
  corresponding rows collected or not*/
  uint32_t                page_filled_status;
  uint32_t                delay;
  Int64                   pts;
  Int64                   stc;
  bool                    totaly_empty;
  bool                    empty;
  uint32_t                lastPacketTicks;
  bool                    ignore_page;
} CAPPRES_TTX_page,*CAPPRES_TTX_PAGE;

/* --- paquet 8/30 --- */
typedef struct
{
  uint16_t    network_id;
  int8_t      time_offset;
  uint32_t    julian_date;
  uint8_t     universal_time[3];

} CAPPRES_TTX_Packet8_30_format1;

typedef struct
{
  uint8_t label_channel_id;
  uint8_t label_update_flag;
  uint8_t prep_record_flag;
  uint8_t PCS_status_sound;
  uint8_t mode_id;
  uint8_t PCS_country;
  uint8_t network1;
  uint8_t day;
  uint8_t month;
  uint8_t hour;
  uint8_t minute;
  uint8_t country2;
  uint8_t network2;
  uint8_t programme_type;

} CAPPRES_TTX_Packet8_30_format2;

typedef struct
{
  uint8_t   designation_code;
  uint8_t   relative_magazine_number;
  uint8_t   page_number;
  uint16_t  page_subcode;

  union
  {
    CAPPRES_TTX_Packet8_30_format1 format1;
    CAPPRES_TTX_Packet8_30_format2 format2;
  } packet_type;

  uint8_t status_display[20];

} CAPPRES_TTX_Packet8_30;


/* Structures driver */
typedef struct CAPPRES_DRIVER_PAGE_Tag
{
  CAPPRES_TTX_page    page;
  uint32_t            key;
  uint8_t             consulted;
  uint8_t             displaySubpage;
} *CAPPRES_DRIVER_PAGE,CAPPRES_DRIVER_page_data;

typedef struct CAPPRES_DRIVER_PACKET_X0_Tag
{
  uint32_t                packet_mask;
  CAPPRES_TTX_header      header;

} CAPPRES_DRIVER_PACKET_X0,*CAPPRES_DRIVER_Packet_X0;

typedef struct  CAPPRES_DRIVER_PACKET_8_30_Tag
{
  uint32_t                  packet_mask;
  CAPPRES_TTX_Packet8_30    packet;
} CAPPRES_DRIVER_PACKET_8_30,*CAPPRES_DRIVER_Packet_8_30;



/* The teletext Driver structure */
typedef struct CAPPRES_TTX_Driver_Tag
{
  bool                            isStarted; /*test if the driver is started, if not: even if it's receives PESs, it will not process them*/

  bool                            withStreamHandle;/*test if the driver was started with a stream handle*/
  uint32_t                        streamHandle; /*the stream handle if started with a stream handle*/

  CAPPROC_DELIVER_REQUEST_HANDLE  capprocID; /*the capproc id if started with a stream handle*/
  ClockValue                      stc;

  size_t                          ptsHi;
  size_t                          ptsLow;
  
  CWB_ArrayHeader                 requestArray[1]; /*driver request array*/
  CAPPRES_EventBufferHandle       eventBuffer; /*driver event buffer to strore procesessd requests results*/

  CAPPRES_DRIVER_PACKET_8_30      packet_8_30[1];
  CAPPRES_DRIVER_PACKET_X0        packet_X0[1];

  bool                            parallel;
  uint8_t                         serialPrevMagazine;
  
  SYSTEMUTIL_RBTREE_Tree_t        pageCache;/*the page cache*/
  
  uint32_t                        subPageDisplayDelay;
  
} *CAPPRES_TTX_Driver;



/******************************************************************************/
SYSTEM_STATUS CAPPRES_DRIVER_Create (CAPPRES_TTX_Driver    *aDriver);

SYSTEM_STATUS CAPPRES_DRIVER_Term (CAPPRES_TTX_Driver    aDriver);

SYSTEM_STATUS CAPPRES_DRIVER_Play (CAPPRES_TTX_Driver    aDriver);
SYSTEM_STATUS CAPPRES_DRIVER_Stop (CAPPRES_TTX_Driver    aDriver);

SYSTEM_STATUS CAPPRES_DRIVER_SetRequest ( CAPPRES_TTX_Driver   aDriver,
                                          uint32_t             request_tag,
                                          uint8_t              request_flags,
                                          uint8_t              magazine_number,
                                          uint8_t              page_number,
                                          uint16_t             page_subcode,
                                          uint32_t             packet_mask,
                                          int                  type);

SYSTEM_STATUS CAPPRES_DRIVER_ClearRequest ( CAPPRES_TTX_Driver   aDriver,
                                            uint32_t             request_tag);


SYSTEM_STATUS CAPPRES_DRIVER_page_free ( uint32_t type, uint32_t ptr_data );

SYSTEM_STATUS CAPPRES_DRIVER_get_data ( uint32_t type,
                                        uint32_t ptr_address_buf,
                                        uint32_t *ptr_buff_page );

SYSTEM_STATUS CAPPRES_DRIVER_SendPes( CAPPRES_TTX_Driver          aDriver,
                                      const unsigned char*        pes,
                                      const unsigned char*        pes_limit );

bool CheckForDisplayableSubPage(CAPPRES_DRIVER_page_data *pagedata);

void *CAPPRES_DRIVER_GetPrevSubPageData( CAPPRES_TTX_Driver   aDriver,
                                         uint16_t             page_number,
                                         uint16_t             page_subcode);

void *CAPPRES_DRIVER_GetNextSubPageData( CAPPRES_TTX_Driver   aDriver,
                                         uint16_t             page_number,
                                         uint16_t             page_subcode);

SYSTEM_STATUS CAPPRES_DRIVER_FlushCache (CAPPRES_TTX_Driver    aDriver);

SYSTEM_STATUS CAPPRES_DRIVER_DisplayCache (CAPPRES_TTX_Driver    aDriver);


void  initDriverCurrentPages (void);

#endif  /* _CAPPRES_MAGAZINE_DRV_H__ */

