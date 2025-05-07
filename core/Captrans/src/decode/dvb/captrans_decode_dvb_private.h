#ifndef __CAPTRANS_DECODE_DVB_PRIVATE_H__
#define __CAPTRANS_DECODE_DVB_PRIVATE_H__

#include "captrans_private_common.h"


/***************************************************************************/
/***************************************************************************/
/*****                                                                 *****/
/*****                             P A G E S                           *****/
/*****                                                                 *****/
/***************************************************************************/
/***************************************************************************/

#define  CAPTRANS_DECODE_DVB_MAX_REGIONS        8U
#define  CAPTRANS_DECODE_DVB_MAX_CLUTS          8U
#define  CAPTRANS_DECODE_DVB_OBJECTS_BUCKETS    16U


/***************************************************************************/
/***************************************************************************/
/*****                                                                 *****/
/*****                         R E G I O N S                           *****/
/*****                                                                 *****/
/***************************************************************************/
/***************************************************************************/

  typedef struct CAPTRANS_DECODE_DVB_RegionObject_tag
  {
    uint16_t  id;
    uint16_t  x_pos;
    uint16_t  y_pos;
    uint8_t   type;
    uint8_t   provider;
    uint8_t   foreground;
    uint8_t   background;

  } CAPTRANS_DECODE_DVB_RegionObject;


  typedef struct CAPTRANS_DECODE_DVB_Region_tag
  {
   /* "static fields" only change on page composition requests
    */
    uint8_t  id;
    uint8_t  depth;
    uint8_t  compatibility;
    uint8_t  clut_id;
    bool     visible;
    bool     fill;
    uint8_t  codepix;
    uint16_t width;
    uint16_t height;
    uint8_t*            data;  /* pixel data */

   /* dynamic fields change more often
    */
    uint16_t pos_x;
    uint16_t pos_y;
    CAPTRANS_DECODE_DVB_RegionObject*  objects;
    uint32_t            object_count;

   /* variables used for object(pixel) decoding */
    uint16_t current_x;
    uint16_t current_y;
    uint8_t* current_pix;
    uint8_t* current_line;
    uint16_t field_height;
    bool error;
    uint16_t current_x_origin;
    uint16_t current_y_origin;
    uint8_t   map_24[4];
    uint8_t   map_28[4];
    uint8_t   map_48[16];
  } CAPTRANS_DECODE_DVB_Region;

/***************************************************************************/
/***************************************************************************/
/*****                                                                 *****/
/*****                             C L U T S                           *****/
/*****                                                                 *****/
/***************************************************************************/
/***************************************************************************/

  typedef struct CAPTRANS_DECODE_DVB_Clut_tag
  {
    uint8_t id;
    CAPTRANS_UTILS_ClutEntry    entries_2[4];
    CAPTRANS_UTILS_ClutEntry    entries_4[16];
    CAPTRANS_UTILS_ClutEntry    entries_8[256];
  } CAPTRANS_DECODE_DVB_Clut;


/***************************************************************************/
/***************************************************************************/
/*****                                                                 *****/
/*****                           O B J E C T S                         *****/
/*****                                                                 *****/
/***************************************************************************/
/***************************************************************************/

  typedef struct CAPTRANS_DECODE_DVB_Object_tag
  {
    struct CAPTRANS_DECODE_DVB_Object_tag*    next;
    uint16_t        id;
    uint8_t         type;
    uint8_t         provider;
    uint16_t        x_pos;
    uint16_t        y_pos;
    uint8_t         foreground;
    uint8_t         background;
    uint8_t         coding;
    bool            no_modify;
    uint8_t*        data;
    uint16_t        top_len;
    uint16_t        bot_len;
    uint32_t        data_len;

  } CAPTRANS_DECODE_DVB_Object;


/***************************************************************************/
/***************************************************************************/
/*****                                                                 *****/
/*****                         D E C O D E R                           *****/
/*****                                                                 *****/
/***************************************************************************/
/***************************************************************************/

typedef struct CAPTRANS_DECODE_DVB_Decoder_tag
{
    uint16_t page_id;
    uint16_t anc_page_id;
    CAPTRANS_OUTPUT_Handle output_handle;
    CAPTRANS_CONTROL_Handle control_handle;
    CAPTRANS_DECODE_PostCue_func post_cue;

    bool active;
    bool new_page;
    int                        timeout;
    ClockValue                 pts;

    uint32_t                    next_region_id;

    /* we only support a fixed number of regions
    */
    uint8_t                         region_count;
    CAPTRANS_DECODE_DVB_Region      regions[ CAPTRANS_DECODE_DVB_MAX_REGIONS ];

    /* we only support a fixed number of cluts
    */
    uint8_t                         clut_count;
    CAPTRANS_DECODE_DVB_Clut        cluts[ CAPTRANS_DECODE_DVB_MAX_CLUTS ];

    /* objects are stored in a simple hash table, and allocated from
    * the composition buffer
    */
    CAPTRANS_DECODE_DVB_Object*         objects[ CAPTRANS_DECODE_DVB_OBJECTS_BUCKETS ];

    uint32_t                        open_cue_count;
    CAPTRANS_OUTPUT_CueHandle       open_cue_handle[CAPTRANS_DECODE_DVB_MAX_REGIONS];

    CAPTRANS_OUTPUT_FontHandle      font_handle;
    CAPTRANS_OUTPUT_StyleHandle     style_handle;
    CAPTRANS_OUTPUT_RegionHandle    default_region_handle;
    CAPTRANS_OUTPUT_ATTRIBUTE_Region default_region;
} CAPTRANS_DECODE_DVB_Decoder;

/***************************************************************************/
/***************************************************************************/
/*****                                                                 *****/
/*****     B i t R e a d e r                                           *****/
/*****                                                                 *****/
/***************************************************************************/
/***************************************************************************/

typedef struct CAPTRANS_DECODE_DVB_BitReader_tag
{
    const uint8_t*  data;
    uint16_t  data_length;
    uint16_t  offset;
    uint8_t current_bits;
    uint8_t bits_available;
} CAPTRANS_DECODE_DVB_BitReader;



#endif /* __CAPTRANS_DECODE_DVB_PRIVATE_H__ */

