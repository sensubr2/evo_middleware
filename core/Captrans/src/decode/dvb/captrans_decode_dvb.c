

#include "systemobject.h"
#include "systemobject_sti.h"

#include "captrans_common.h"
#include "captrans_private_common.h"
#include "captrans_utils.h"
#include "captrans_decode_dvb.h"
#include "captrans_decode_dvb_private.h"

#define CAPTRANS_DECODE_DVB_DEFAULT_WIDTH 720U
#define CAPTRANS_DECODE_DVB_DEFAULT_HEIGHT 576U
#define CAPTRANS_DECODE_DVB_DEFAULT_LINES 36U
#define CAPTRANS_DECODE_DVB_DEFAULT_CHARS_PER_LINE 45U


/***************************************************************************/

static const CAPTRANS_UTILS_ClutEntry  default_2[4] =
    {
        {0x00U, 0x00U, 0x00U, 0x00U},
        {0xFFU, 0xFFU, 0xFFU, 0xFFU},
        {0x00U, 0x00U, 0x00U, 0xFFU},
        {0x7FU, 0x7FU, 0x7FU, 0xFFU}
    };

static const CAPTRANS_UTILS_ClutEntry  default_4[16] =
    {
        {0x00U, 0x00U, 0x00U, 0x00U},

        {0x00U, 0x00U, 0xFFU, 0xFFU},
        {0x00U, 0xFFU, 0x00U, 0xFFU},
        {0x00U, 0xFFU, 0xFFU, 0xFFU},
        {0xFFU, 0x00U, 0x00U, 0xFFU},
        {0xFFU, 0x00U, 0xFFU, 0xFFU},
        {0xFFU, 0xFFU, 0x00U, 0xFFU},
        {0xFFU, 0xFFU, 0xFFU, 0xFFU},

        {0x00U, 0x00U, 0x00U, 0xFFU},
        {0x00U, 0x00U, 0x7FU, 0xFFU},
        {0x00U, 0x7FU, 0x00U, 0xFFU},
        {0x00U, 0x7FU, 0x7FU, 0xFFU},
        {0x7FU, 0x00U, 0x00U, 0xFFU},
        {0x7FU, 0x00U, 0x7FU, 0xFFU},
        {0x7FU, 0x7FU, 0x00U, 0xFFU},
        {0x7FU, 0x7FU, 0x7FU, 0xFFU}
    };

static const CAPTRANS_UTILS_ClutEntry  default_8[256] =
    {
        {0x00U, 0x00U, 0x00U, 0x00U}, {0x00U, 0x00U, 0x00U, 0x7FU}, {0x00U, 0x00U, 0xAAU, 0xFFU}, {0x00U, 0x00U, 0xAAU, 0x7FU},
        {0x00U, 0xAAU, 0x00U, 0xFFU}, {0x00U, 0xAAU, 0x00U, 0x7FU}, {0x00U, 0xAAU, 0xAAU, 0xFFU}, {0x00U, 0xAAU, 0xAAU, 0x7FU},
        {0xAAU, 0x00U, 0x00U, 0xFFU}, {0xAAU, 0x00U, 0x00U, 0x7FU}, {0xAAU, 0x00U, 0xAAU, 0xFFU}, {0xAAU, 0x00U, 0xAAU, 0x7FU},
        {0xAAU, 0xAAU, 0x00U, 0xFFU}, {0xAAU, 0xAAU, 0x00U, 0x7FU}, {0xAAU, 0xAAU, 0xAAU, 0xFFU}, {0xAAU, 0xAAU, 0xAAU, 0x7FU},
        {0x7FU, 0x7FU, 0x7FU, 0xFFU}, {0x00U, 0x00U, 0x00U, 0xFFU}, {0x7FU, 0x7FU, 0xD4U, 0xFFU}, {0x00U, 0x00U, 0x55U, 0xFFU},
        {0x7FU, 0xD4U, 0x7FU, 0xFFU}, {0x00U, 0x55U, 0x00U, 0xFFU}, {0x7FU, 0xD4U, 0xD4U, 0xFFU}, {0x00U, 0x55U, 0x55U, 0xFFU},
        {0xD4U, 0x7FU, 0x7FU, 0xFFU}, {0x55U, 0x00U, 0x00U, 0xFFU}, {0xD4U, 0x7FU, 0xD4U, 0xFFU}, {0x55U, 0x00U, 0x55U, 0xFFU},
        {0xD4U, 0xD4U, 0x7FU, 0xFFU}, {0x55U, 0x55U, 0x00U, 0xFFU}, {0xD4U, 0xD4U, 0xD4U, 0xFFU}, {0x55U, 0x55U, 0x55U, 0xFFU},
        {0x00U, 0x00U, 0xFFU, 0xAAU}, {0x00U, 0x00U, 0x55U, 0x7FU}, {0x00U, 0x00U, 0xFFU, 0xFFU}, {0x00U, 0x00U, 0xFFU, 0x7FU},
        {0x00U, 0xAAU, 0x55U, 0xFFU}, {0x00U, 0xAAU, 0x55U, 0x7FU}, {0x00U, 0xAAU, 0xFFU, 0xFFU}, {0x00U, 0xAAU, 0xFFU, 0x7FU},
        {0xAAU, 0x00U, 0x55U, 0xFFU}, {0xAAU, 0x00U, 0x55U, 0x7FU}, {0xAAU, 0x00U, 0xFFU, 0xFFU}, {0xAAU, 0x00U, 0xFFU, 0x7FU},
        {0xAAU, 0xAAU, 0x55U, 0xFFU}, {0xAAU, 0xAAU, 0x55U, 0x7FU}, {0xAAU, 0xAAU, 0xFFU, 0xFFU}, {0xAAU, 0xAAU, 0xFFU, 0x7FU},
        {0x7FU, 0x7FU, 0xAAU, 0xFFU}, {0x00U, 0x00U, 0x2AU, 0xFFU}, {0x7FU, 0x7FU, 0xFFU, 0xFFU}, {0x00U, 0x00U, 0x7FU, 0xFFU},
        {0x7FU, 0xD4U, 0xAAU, 0xFFU}, {0x00U, 0x55U, 0x2AU, 0xFFU}, {0x7FU, 0xD4U, 0xFFU, 0xFFU}, {0x00U, 0x55U, 0x7FU, 0xFFU},
        {0xD4U, 0x7FU, 0xAAU, 0xFFU}, {0x55U, 0x00U, 0x2AU, 0xFFU}, {0xD4U, 0x7FU, 0xFFU, 0xFFU}, {0x55U, 0x00U, 0x7FU, 0xFFU},
        {0xD4U, 0xD4U, 0xAAU, 0xFFU}, {0x55U, 0x55U, 0x2AU, 0xFFU}, {0xD4U, 0xD4U, 0xFFU, 0xFFU}, {0x55U, 0x55U, 0x7FU, 0xFFU},
        {0x00U, 0xFFU, 0x00U, 0xAAU}, {0x00U, 0x55U, 0x00U, 0x7FU}, {0x00U, 0x55U, 0xAAU, 0xFFU}, {0x00U, 0x55U, 0xAAU, 0x7FU},
        {0x00U, 0xFFU, 0x00U, 0xFFU}, {0x00U, 0xFFU, 0x00U, 0x7FU}, {0x00U, 0xFFU, 0xAAU, 0xFFU}, {0x00U, 0xFFU, 0xAAU, 0x7FU},
        {0xAAU, 0x55U, 0x00U, 0xFFU}, {0xAAU, 0x55U, 0x00U, 0x7FU}, {0xAAU, 0x55U, 0xAAU, 0xFFU}, {0xAAU, 0x55U, 0xAAU, 0x7FU},
        {0xAAU, 0xFFU, 0x00U, 0xFFU}, {0xAAU, 0xFFU, 0x00U, 0x7FU}, {0xAAU, 0xFFU, 0xAAU, 0xFFU}, {0xAAU, 0xFFU, 0xAAU, 0x7FU},
        {0x7FU, 0xAAU, 0x7FU, 0xFFU}, {0x00U, 0x2AU, 0x00U, 0xFFU}, {0x7FU, 0xAAU, 0xD4U, 0xFFU}, {0x00U, 0x2AU, 0x55U, 0xFFU},
        {0x7FU, 0xFFU, 0x7FU, 0xFFU}, {0x00U, 0x7FU, 0x00U, 0xFFU}, {0x7FU, 0xFFU, 0xD4U, 0xFFU}, {0x00U, 0x7FU, 0x55U, 0xFFU},
        {0xD4U, 0xAAU, 0x7FU, 0xFFU}, {0x55U, 0x2AU, 0x00U, 0xFFU}, {0xD4U, 0xAAU, 0xD4U, 0xFFU}, {0x55U, 0x2AU, 0x55U, 0xFFU},
        {0xD4U, 0xFFU, 0x7FU, 0xFFU}, {0x55U, 0x7FU, 0x00U, 0xFFU}, {0xD4U, 0xFFU, 0xD4U, 0xFFU}, {0x55U, 0x7FU, 0x55U, 0xFFU},
        {0x00U, 0xFFU, 0xFFU, 0xAAU}, {0x00U, 0x55U, 0x55U, 0x7FU}, {0x00U, 0x55U, 0xFFU, 0xFFU}, {0x00U, 0x55U, 0xFFU, 0x7FU},
        {0x00U, 0xFFU, 0x55U, 0xFFU}, {0x00U, 0xFFU, 0x55U, 0x7FU}, {0x00U, 0xFFU, 0xFFU, 0xFFU}, {0x00U, 0xFFU, 0xFFU, 0x7FU},
        {0xAAU, 0x55U, 0x55U, 0xFFU}, {0xAAU, 0x55U, 0x55U, 0x7FU}, {0xAAU, 0x55U, 0xFFU, 0xFFU}, {0xAAU, 0x55U, 0xFFU, 0x7FU},
        {0xAAU, 0xFFU, 0x55U, 0xFFU}, {0xAAU, 0xFFU, 0x55U, 0x7FU}, {0xAAU, 0xFFU, 0xFFU, 0xFFU}, {0xAAU, 0xFFU, 0xFFU, 0x7FU},
        {0x7FU, 0xAAU, 0xAAU, 0xFFU}, {0x00U, 0x2AU, 0x2AU, 0xFFU}, {0x7FU, 0xAAU, 0xFFU, 0xFFU}, {0x00U, 0x2AU, 0x7FU, 0xFFU},
        {0x7FU, 0xFFU, 0xAAU, 0xFFU}, {0x00U, 0x7FU, 0x2AU, 0xFFU}, {0x7FU, 0xFFU, 0xFFU, 0xFFU}, {0x00U, 0x7FU, 0x7FU, 0xFFU},
        {0xD4U, 0xAAU, 0xAAU, 0xFFU}, {0x55U, 0x2AU, 0x2AU, 0xFFU}, {0xD4U, 0xAAU, 0xFFU, 0xFFU}, {0x55U, 0x2AU, 0x7FU, 0xFFU},
        {0xD4U, 0xFFU, 0xAAU, 0xFFU}, {0x55U, 0x7FU, 0x2AU, 0xFFU}, {0xD4U, 0xFFU, 0xFFU, 0xFFU}, {0x55U, 0x7FU, 0x7FU, 0xFFU},
        {0xFFU, 0x00U, 0x00U, 0xAAU}, {0x55U, 0x00U, 0x00U, 0x7FU}, {0x55U, 0x00U, 0xAAU, 0xFFU}, {0x55U, 0x00U, 0xAAU, 0x7FU},
        {0x55U, 0xAAU, 0x00U, 0xFFU}, {0x55U, 0xAAU, 0x00U, 0x7FU}, {0x55U, 0xAAU, 0xAAU, 0xFFU}, {0x55U, 0xAAU, 0xAAU, 0x7FU},
        {0xFFU, 0x00U, 0x00U, 0xFFU}, {0xFFU, 0x00U, 0x00U, 0x7FU}, {0xFFU, 0x00U, 0xAAU, 0xFFU}, {0xFFU, 0x00U, 0xAAU, 0x7FU},
        {0xFFU, 0xAAU, 0x00U, 0xFFU}, {0xFFU, 0xAAU, 0x00U, 0x7FU}, {0xFFU, 0xAAU, 0xAAU, 0xFFU}, {0xFFU, 0xAAU, 0xAAU, 0x7FU},
        {0xAAU, 0x7FU, 0x7FU, 0xFFU}, {0x2AU, 0x00U, 0x00U, 0xFFU}, {0xAAU, 0x7FU, 0xD4U, 0xFFU}, {0x2AU, 0x00U, 0x55U, 0xFFU},
        {0xAAU, 0xD4U, 0x7FU, 0xFFU}, {0x2AU, 0x55U, 0x00U, 0xFFU}, {0xAAU, 0xD4U, 0xD4U, 0xFFU}, {0x2AU, 0x55U, 0x55U, 0xFFU},
        {0xFFU, 0x7FU, 0x7FU, 0xFFU}, {0x7FU, 0x00U, 0x00U, 0xFFU}, {0xFFU, 0x7FU, 0xD4U, 0xFFU}, {0x7FU, 0x00U, 0x55U, 0xFFU},
        {0xFFU, 0xD4U, 0x7FU, 0xFFU}, {0x7FU, 0x55U, 0x00U, 0xFFU}, {0xFFU, 0xD4U, 0xD4U, 0xFFU}, {0x7FU, 0x55U, 0x55U, 0xFFU},
        {0xFFU, 0x00U, 0xFFU, 0xAAU}, {0x55U, 0x00U, 0x55U, 0x7FU}, {0x55U, 0x00U, 0xFFU, 0xFFU}, {0x55U, 0x00U, 0xFFU, 0x7FU},
        {0x55U, 0xAAU, 0x55U, 0xFFU}, {0x55U, 0xAAU, 0x55U, 0x7FU}, {0x55U, 0xAAU, 0xFFU, 0xFFU}, {0x55U, 0xAAU, 0xFFU, 0x7FU},
        {0xFFU, 0x00U, 0x55U, 0xFFU}, {0xFFU, 0x00U, 0x55U, 0x7FU}, {0xFFU, 0x00U, 0xFFU, 0xFFU}, {0xFFU, 0x00U, 0xFFU, 0x7FU},
        {0xFFU, 0xAAU, 0x55U, 0xFFU}, {0xFFU, 0xAAU, 0x55U, 0x7FU}, {0xFFU, 0xAAU, 0xFFU, 0xFFU}, {0xFFU, 0xAAU, 0xFFU, 0x7FU},
        {0xAAU, 0x7FU, 0xAAU, 0xFFU}, {0x2AU, 0x00U, 0x2AU, 0xFFU}, {0xAAU, 0x7FU, 0xFFU, 0xFFU}, {0x2AU, 0x00U, 0x7FU, 0xFFU},
        {0xAAU, 0xD4U, 0xAAU, 0xFFU}, {0x2AU, 0x55U, 0x2AU, 0xFFU}, {0xAAU, 0xD4U, 0xFFU, 0xFFU}, {0x2AU, 0x55U, 0x7FU, 0xFFU},
        {0xFFU, 0x7FU, 0xAAU, 0xFFU}, {0x7FU, 0x00U, 0x2AU, 0xFFU}, {0xFFU, 0x7FU, 0xFFU, 0xFFU}, {0x7FU, 0x00U, 0x7FU, 0xFFU},
        {0xFFU, 0xD4U, 0xAAU, 0xFFU}, {0x7FU, 0x55U, 0x2AU, 0xFFU}, {0xFFU, 0xD4U, 0xFFU, 0xFFU}, {0x7FU, 0x55U, 0x7FU, 0xFFU},
        {0xFFU, 0xFFU, 0x00U, 0xAAU}, {0x55U, 0x55U, 0x00U, 0x7FU}, {0x55U, 0x55U, 0xAAU, 0xFFU}, {0x55U, 0x55U, 0xAAU, 0x7FU},
        {0x55U, 0xFFU, 0x00U, 0xFFU}, {0x55U, 0xFFU, 0x00U, 0x7FU}, {0x55U, 0xFFU, 0xAAU, 0xFFU}, {0x55U, 0xFFU, 0xAAU, 0x7FU},
        {0xFFU, 0x55U, 0x00U, 0xFFU}, {0xFFU, 0x55U, 0x00U, 0x7FU}, {0xFFU, 0x55U, 0xAAU, 0xFFU}, {0xFFU, 0x55U, 0xAAU, 0x7FU},
        {0xFFU, 0xFFU, 0x00U, 0xFFU}, {0xFFU, 0xFFU, 0x00U, 0x7FU}, {0xFFU, 0xFFU, 0xAAU, 0xFFU}, {0xFFU, 0xFFU, 0xAAU, 0x7FU},
        {0xAAU, 0xAAU, 0x7FU, 0xFFU}, {0x2AU, 0x2AU, 0x00U, 0xFFU}, {0xAAU, 0xAAU, 0xD4U, 0xFFU}, {0x2AU, 0x2AU, 0x55U, 0xFFU},
        {0xAAU, 0xFFU, 0x7FU, 0xFFU}, {0x2AU, 0x7FU, 0x00U, 0xFFU}, {0xAAU, 0xFFU, 0xD4U, 0xFFU}, {0x2AU, 0x7FU, 0x55U, 0xFFU},
        {0xFFU, 0xAAU, 0x7FU, 0xFFU}, {0x7FU, 0x2AU, 0x00U, 0xFFU}, {0xFFU, 0xAAU, 0xD4U, 0xFFU}, {0x7FU, 0x2AU, 0x55U, 0xFFU},
        {0xFFU, 0xFFU, 0x7FU, 0xFFU}, {0x7FU, 0x7FU, 0x00U, 0xFFU}, {0xFFU, 0xFFU, 0xD4U, 0xFFU}, {0x7FU, 0x7FU, 0x55U, 0xFFU},
        {0xFFU, 0xFFU, 0xFFU, 0xAAU}, {0x55U, 0x55U, 0x55U, 0x7FU}, {0x55U, 0x55U, 0xFFU, 0xFFU}, {0x55U, 0x55U, 0xFFU, 0x7FU},
        {0x55U, 0xFFU, 0x55U, 0xFFU}, {0x55U, 0xFFU, 0x55U, 0x7FU}, {0x55U, 0xFFU, 0xFFU, 0xFFU}, {0x55U, 0xFFU, 0xFFU, 0x7FU},
        {0xFFU, 0x55U, 0x55U, 0xFFU}, {0xFFU, 0x55U, 0x55U, 0x7FU}, {0xFFU, 0x55U, 0xFFU, 0xFFU}, {0xFFU, 0x55U, 0xFFU, 0x7FU},
        {0xFFU, 0xFFU, 0x55U, 0xFFU}, {0xFFU, 0xFFU, 0x55U, 0x7FU}, {0xFFU, 0xFFU, 0xFFU, 0xFFU}, {0xFFU, 0xFFU, 0xFFU, 0x7FU},
        {0xAAU, 0xAAU, 0xAAU, 0xFFU}, {0x2AU, 0x2AU, 0x2AU, 0xFFU}, {0xAAU, 0xAAU, 0xFFU, 0xFFU}, {0x2AU, 0x2AU, 0x7FU, 0xFFU},
        {0xAAU, 0xFFU, 0xAAU, 0xFFU}, {0x2AU, 0x7FU, 0x2AU, 0xFFU}, {0xAAU, 0xFFU, 0xFFU, 0xFFU}, {0x2AU, 0x7FU, 0x7FU, 0xFFU},
        {0xFFU, 0xAAU, 0xAAU, 0xFFU}, {0x7FU, 0x2AU, 0x2AU, 0xFFU}, {0xFFU, 0xAAU, 0xFFU, 0xFFU}, {0x7FU, 0x2AU, 0x7FU, 0xFFU},
        {0xFFU, 0xFFU, 0xAAU, 0xFFU}, {0x7FU, 0x7FU, 0x2AU, 0xFFU}, {0xFFU, 0xFFU, 0xFFU, 0xFFU}, {0x7FU, 0x7FU, 0x7FU, 0xFFU}
    };

static const uint8_t  default_24[4U] = { 0x0U, 0x7U, 0x8U, 0xFU };
static const uint8_t  default_28[4U] = { 0x00U, 0x77U, 0x88U, 0xFFU };
static const uint8_t  default_48[16U] = { 0x00U, 0x11U, 0x22U, 0x33U, 0x44U, 0x55U, 0x66U, 0x77U, 0x88U, 0x99U, 0xAAU, 0xBBU, 0xCCU, 0xDDU, 0xEEU, 0xFFU };

/***************************************************************************/

static CAPTRANS_DECODE_DVB_Region* CAPTRANS_DECODE_DVB_FindRegion(CAPTRANS_DECODE_DVB_Decoder* decoder, uint8_t region_id, bool create );
static CAPTRANS_DECODE_DVB_Clut* CAPTRANS_DECODE_DVB_FindClut( CAPTRANS_DECODE_DVB_Decoder* decoder, uint8_t clut_id, bool create );
static CAPTRANS_DECODE_DVB_Object* CAPTRANS_DECODE_DVB_FindObject( CAPTRANS_DECODE_DVB_Decoder* decoder, uint16_t obj_id, bool create );

static SYSTEM_STATUS CAPTRANS_DECODE_DVB_ProcessPageCompositionSegment( CAPTRANS_DECODE_DVB_Decoder* decoder,
                              const uint8_t*  data,
                              uint16_t  data_length,
                              ClockValue pts );
static SYSTEM_STATUS CAPTRANS_DECODE_DVB_ProcessRegionCompositionSegment( CAPTRANS_DECODE_DVB_Decoder*           decoder,
                              const uint8_t*  data,
                              const uint16_t  data_length );
static SYSTEM_STATUS CAPTRANS_DECODE_DVB_ProcessClutDefinitionSegment( CAPTRANS_DECODE_DVB_Decoder* decoder,
                                  const uint8_t* data,
                                  uint16_t data_length);
static SYSTEM_STATUS CAPTRANS_DECODE_DVB_ObjectDataSegment( CAPTRANS_DECODE_DVB_Decoder*           decoder,
                                  const uint8_t*  data,
                                  uint16_t data_length );
static SYSTEM_STATUS CAPTRANS_DECODE_DVB_DisplayDefinitionSegment( CAPTRANS_DECODE_DVB_Decoder*           decoder,
                                  const uint8_t*  data,
                                  uint16_t data_length );

static SYSTEM_STATUS CAPTRANS_DECODE_DVB_EndOfDisplaySet(CAPTRANS_DECODE_DVB_Decoder* decoder);

static void CAPTRANS_DECODE_DVB_ClutInit( CAPTRANS_DECODE_DVB_Clut*  clut );
static void CAPTRANS_DECODE_DVB_PageReset( CAPTRANS_DECODE_DVB_Decoder* decoder );

static void CAPTRANS_DECODE_DVB_DrawObject( const CAPTRANS_DECODE_DVB_Decoder* decoder,
                        CAPTRANS_DECODE_DVB_Region* region,
                        const CAPTRANS_DECODE_DVB_Object* object,
                        uint16_t x0,
                        uint16_t y0 );
static bool CAPTRANS_DECODE_DVB_DrawObjectPixelData_2bit(
                        CAPTRANS_DECODE_DVB_BitReader * reader,
                        CAPTRANS_DECODE_DVB_Region* region);
static bool CAPTRANS_DECODE_DVB_DrawObjectPixelData_4bit(
                        CAPTRANS_DECODE_DVB_BitReader * reader,
                        CAPTRANS_DECODE_DVB_Region* region);
static bool CAPTRANS_DECODE_DVB_DrawObjectPixelData_8bit(
                        CAPTRANS_DECODE_DVB_BitReader * reader,
                        CAPTRANS_DECODE_DVB_Region* region);
static void CAPTRANS_DECODE_DVB_DrawObjectPixelData(
                        CAPTRANS_DECODE_DVB_Region* region,
                        const uint8_t*  data,
                        uint16_t  data_len);

static void CAPTRANS_DECODE_DVB_DrawObjectWriterInit(CAPTRANS_DECODE_DVB_Region* region, uint16_t x0, uint16_t y0);
static void CAPTRANS_DECODE_DVB_DrawObjectWriterRun(CAPTRANS_DECODE_DVB_Region* region, uint8_t code_bits, uint8_t code, uint16_t count );
static void CAPTRANS_DECODE_DVB_DrawObjectWriterNewLine(CAPTRANS_DECODE_DVB_Region* region);

static void CAPTRANS_DECODE_DVB_BitReader_Init( CAPTRANS_DECODE_DVB_BitReader* reader, const uint8_t*  data, uint16_t data_length );
static void CAPTRANS_DECODE_DVB_BitReader_Align(CAPTRANS_DECODE_DVB_BitReader*  reader);
static uint8_t CAPTRANS_DECODE_DVB_BitReader_Get( CAPTRANS_DECODE_DVB_BitReader*  reader, uint8_t bits, bool *code_error  );

/***************************************************************************/

/*===========================================================================*/
/**  @brief Create a new decode context.
  *
  *  @param[out] decode - returns decode handle
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_DVB_New(CAPTRANS_DECODER_Handle *decode)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_DECODE_DVB_Decoder* aDecoder;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_DVB_New");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    aDecoder = (CAPTRANS_DECODE_DVB_Decoder*)CAPTRANS_ALLOC(sizeof (CAPTRANS_DECODE_DVB_Decoder));
    if (aDecoder)
    {
        CAPTRANS_MEMSET(aDecoder, 0, sizeof(CAPTRANS_DECODE_DVB_Decoder));
        aDecoder->next_region_id = 1U;

        status = SYSTEMUTIL_HDL_Create(g_captrans_utils_hdl_client_id, aDecoder, decode);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to create handle for decoder"));
            (void)CAPTRANS_FREE(aDecoder);
            status = CAPTRANS_STATUS_NOT_OK;
        }
        else
        {
            status = CAPTRANS_STATUS_OK;
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Deletes a decode context.
  *
  *  @param[in] decode - decode handle of context
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_DVB_Delete(CAPTRANS_DECODER_Handle decode)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DECODE_DVB_Decoder* aDecoder;
    uint32_t i;
    CAPTRANS_DECODE_DVB_Object  *next_pobject;
    CAPTRANS_DECODE_DVB_Object  *pobject;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_DVB_Delete");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    status = SYSTEMUTIL_HDL_GetObject(decode,(void**)&aDecoder);
    if(!SYSTEM_STATUS_IS_OK(status) || (aDecoder == NULL))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get decoder from handle"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        for(i = 0U; i < CAPTRANS_DECODE_DVB_OBJECTS_BUCKETS; i++)
        {
            pobject = aDecoder->objects[i];
            while(pobject != NULL)
            {
                if(pobject->data != NULL)
                {
                    (void)CAPTRANS_FREE(pobject->data);
                }

                next_pobject = pobject->next;
                (void)CAPTRANS_FREE(pobject);
                pobject = next_pobject;
            }
        }

        for(i = 0U; i < aDecoder->region_count; i++)
        {
            if(aDecoder->regions[i].data != NULL)
            {
                (void)CAPTRANS_FREE(aDecoder->regions[i].data);
            }
            if(aDecoder->regions[i].objects)
            {
                (void)CAPTRANS_FREE(aDecoder->regions[i].objects);
            }
        }

        (void)CAPTRANS_FREE(aDecoder);
    }

    status |= SYSTEMUTIL_HDL_Destroy(decode);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to destroy handle for decoder"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Initializes a decode context.
  *
  *  @param[in] decode          - decode handle of context
  *  @param[in] output_handle   - handle of output content
  *  @param[in] sti_handle      - STI System object containing decoder config
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_DVB_Init(CAPTRANS_DECODER_Handle decode, CAPTRANS_OUTPUT_Handle output_handle, CAPTRANS_CONTROL_Handle control_handle, CAPTRANS_DECODE_PostCue_func post_cue, SYSTEMOBJECT_HANDLE sti_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DECODE_DVB_Decoder* aDecoder;
    CAPTRANS_OUTPUT_ATTRIBUTE_Font font;
    CAPTRANS_OUTPUT_ATTRIBUTE_Style style;
    uint32_t page_id;
    uint32_t anc_page_id;
    uint32_t subtitle_type;
    SYSTEMLANG_ISO639 language;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_DVB_Init");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    status = SYSTEMOBJECT_GetInteger(sti_handle, SYSTEMOBJECT_STI_PROPID_I_COMPOSITION_PAGE_ID, &page_id);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to get composition page id"));
    }
    status = SYSTEMOBJECT_GetInteger(sti_handle, SYSTEMOBJECT_STI_PROPID_I_ANCILLARY_PAGE_ID, &anc_page_id);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to get ancillary page id"));
    }
    status = SYSTEMOBJECT_GetInteger(sti_handle, SYSTEMOBJECT_STI_PROPID_I_TYPE, &subtitle_type);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to get type"));
    }
    status = SYSTEMOBJECT_GetLanguage(sti_handle, SYSTEMOBJECT_STI_PROPID_LANG_ISO639, &language);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to get language"));
    }

    status = SYSTEMUTIL_HDL_GetObject(decode,(void**)&aDecoder);
    if(!SYSTEM_STATUS_IS_OK(status) || (aDecoder == NULL))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get decoder from handle"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        status = CAPTRANS_STATUS_OK;

        DIAG_LOG_INFO(CAPTRANS_LogID, ("Configured DVB Decoder page_id=%u, anc_page_id=%u", page_id, anc_page_id));

        aDecoder->output_handle     = output_handle;
        aDecoder->control_handle    = control_handle;
        aDecoder->post_cue          = post_cue;
        aDecoder->page_id           = (uint16_t)page_id;
        aDecoder->anc_page_id       = (uint16_t)anc_page_id;
        aDecoder->open_cue_count    = 0U;
        CAPTRANS_MEMSET(aDecoder->open_cue_handle, 0, sizeof(aDecoder->open_cue_handle));

        aDecoder->timeout = -1;

        font.family = (const uint8_t*)"\"Tiresias\",sans-serif";
        font.size = CAPTRANS_DECODE_DVB_DEFAULT_HEIGHT/CAPTRANS_DECODE_DVB_DEFAULT_LINES;
        font.width= CAPTRANS_DECODE_DVB_DEFAULT_WIDTH/CAPTRANS_DECODE_DVB_DEFAULT_CHARS_PER_LINE;
        font.font_style = CAPTRANS_OUTPUT_STYLE_FONT_STYLE_Normal;
        font.bold = false;

        status |= CAPTRANS_OUTPUT_addFont(aDecoder->output_handle, &aDecoder->font_handle);
        status |= CAPTRANS_OUTPUT_setFontAttributes(aDecoder->font_handle, &font);

        style.parent_style_handle = CAPTRANS_HANDLE_INVALID;
        style.flags = 0U;
        style.font_handle = aDecoder->font_handle;
        style.wrap = false;

        status |= CAPTRANS_OUTPUT_addStyle(aDecoder->output_handle, &aDecoder->style_handle);
        status |= CAPTRANS_OUTPUT_setStyleAttributes(aDecoder->style_handle, &style);

        CAPTRANS_MEMSET(&aDecoder->default_region, 0, sizeof(aDecoder->default_region));
        aDecoder->default_region.region_id = (const uint8_t*)"Default";
        aDecoder->default_region.width = CAPTRANS_DECODE_DVB_DEFAULT_WIDTH;
        aDecoder->default_region.height = CAPTRANS_DECODE_DVB_DEFAULT_HEIGHT;
        aDecoder->default_region.lines = CAPTRANS_DECODE_DVB_DEFAULT_LINES;
        aDecoder->default_region.regionAnchorX = 0U;
        aDecoder->default_region.regionAnchorY = 0U;
        aDecoder->default_region.regionViewportAnchorX = 0U;
        aDecoder->default_region.regionViewportAnchorY = 0U;
        aDecoder->default_region.scroll = CAPTRANS_OUTPUT_REGION_Scroll_Unset;
        aDecoder->default_region.style_handle = aDecoder->style_handle;
        aDecoder->default_region.language = language;
        switch(subtitle_type)
        {
        case SYSTEMOBJECT_STI_SUBTITLE_TYPE_STANDARD:
            aDecoder->default_region.aspect_width = 4U;
            aDecoder->default_region.aspect_height = 3U;
            aDecoder->default_region.hard_of_heaing= false;
            break;
        case SYSTEMOBJECT_STI_SUBTITLE_TYPE_STANDARD_4_TO_3:
            aDecoder->default_region.aspect_width = 4U;
            aDecoder->default_region.aspect_height = 3U;
            aDecoder->default_region.hard_of_heaing = false;
            break;
        case SYSTEMOBJECT_STI_SUBTITLE_TYPE_STANDARD_16_TO_9:
            aDecoder->default_region.aspect_width = 16U;
            aDecoder->default_region.aspect_height = 9U;
            aDecoder->default_region.hard_of_heaing = false;
            break;
        case SYSTEMOBJECT_STI_SUBTITLE_TYPE_STANDARD_2_21_TO_1:
            aDecoder->default_region.aspect_width = 221U;
            aDecoder->default_region.aspect_height = 100U;
            aDecoder->default_region.hard_of_heaing = false;
            break;
        case SYSTEMOBJECT_STI_SUBTITLE_TYPE_HARD_OF_HEARING:
            aDecoder->default_region.aspect_width = 4U;
            aDecoder->default_region.aspect_height = 3U;
            aDecoder->default_region.hard_of_heaing = true;
            break;
        case SYSTEMOBJECT_STI_SUBTITLE_TYPE_HARD_OF_HEARING_4_TO_3:
            aDecoder->default_region.aspect_width = 4U;
            aDecoder->default_region.aspect_height = 3U;
            aDecoder->default_region.hard_of_heaing = true;
            break;
        case SYSTEMOBJECT_STI_SUBTITLE_TYPE_HARD_OF_HEARING_16_TO_9:
            aDecoder->default_region.aspect_width = 16U;
            aDecoder->default_region.aspect_height = 9U;
            aDecoder->default_region.hard_of_heaing = true;
            break;
        case SYSTEMOBJECT_STI_SUBTITLE_TYPE_HARD_OF_HEARING_2_21_TO_1:
            aDecoder->default_region.aspect_width = 221U;
            aDecoder->default_region.aspect_height = 100U;
            aDecoder->default_region.hard_of_heaing = true;
            break;
        default:
            aDecoder->default_region.aspect_width = 4U;
            aDecoder->default_region.aspect_height = 3U;
            aDecoder->default_region.hard_of_heaing = true;
            break;
        }

        status |= CAPTRANS_OUTPUT_addRegion(aDecoder->output_handle, &aDecoder->default_region_handle);
        status |= CAPTRANS_OUTPUT_setRegionAttributes(aDecoder->default_region_handle, &aDecoder->default_region);
        status |= CAPTRANS_OUTPUT_setDefaultRegion(aDecoder->output_handle, aDecoder->default_region_handle);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Terminates a decode context. The decode should output any
  *  pending data at this point
  *
  *  @param[in] decode - decode handle of context
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_DVB_Term(CAPTRANS_DECODER_Handle decode)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DECODE_DVB_Decoder *aDecoder;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_DVB_Term");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    status = SYSTEMUTIL_HDL_GetObject(decode,(void**)&aDecoder);
    if(!SYSTEM_STATUS_IS_OK(status) || (aDecoder == NULL))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get decoder from handle"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        status = CAPTRANS_STATUS_OK;
        status |= CAPTRANS_OUTPUT_setDefaultRegion(aDecoder->output_handle, CAPTRANS_HANDLE_INVALID);
        status |= CAPTRANS_OUTPUT_removeFont(aDecoder->font_handle);
        status |= CAPTRANS_OUTPUT_removeStyle(aDecoder->style_handle);
        status |= CAPTRANS_OUTPUT_removeRegion(aDecoder->default_region_handle);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Decodes a section of data
  *
  *  @param[in] decode      - decode handle of context
  *  @param[in] pts         - presentation time stamp associated with data
  *  @param[in] data        - data to decode
  *  @param[in] data_length - the number of bytes that are ready for reading from the
  *             transfer buffer
  *  @param[in] aux_data - a bitfield that contains the data_complete and
  *             reset_occurred flags
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_DECODE_DVB_DecodeData(CAPTRANS_DECODER_Handle decode, ClockValue pts, const uint8_t* data, uint32_t data_length, CAPTRANS_INPUT_FLAGS aux_data)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_DECODE_DVB_Decoder *aDecoder;
    uint8_t segment_type;
    uint16_t page_id;
    uint32_t offset;
    uint16_t segment_length;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_DVB_DecodeData");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    status = SYSTEMUTIL_HDL_GetObject(decode,(void**)&aDecoder);
    if(!SYSTEM_STATUS_IS_OK(status) || (aDecoder == NULL))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get decoder from handle"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        status = CAPTRANS_STATUS_OK;
        if(aux_data == CAPTRANS_INPUT_FLAG_RESET_OCCURRED)
        {
            DIAG_LOG_INFO(CAPTRANS_LogID, ("Reset DVB decoder"));
            CAPTRANS_DECODE_DVB_PageReset(aDecoder);
            aDecoder->open_cue_count = 0U;
        }
        else if(aux_data == CAPTRANS_INPUT_FLAG_DATA_COMPLETE)
        {
            DIAG_LOG_INFO(CAPTRANS_LogID, ("DVB decoder recieved %u bytes of data", data_length));

            offset = 0U;
            /* check data_identifier and subtitle_stream_id
            */
            if(data_length < 3U)
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Invalid data_length"));
                status = CAPTRANS_STATUS_NOT_OK;
            }
            else if (data[offset++] != 0x20U)
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Invalid data_identifier"));
                status = CAPTRANS_STATUS_NOT_OK;
            }
            else if (data[offset++] != 0x00U)
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Invalid subtitle_stream_id"));
                status = CAPTRANS_STATUS_NOT_OK;
            }
            else
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_DECODE_DVB_DecodeData"));
                 DIAG_LOG_INFO(CAPTRANS_LogID, ("DVB decoder  data[offset] 0x%x",  data[offset]));
                while((CAPTRANS_STATUS_OK == status) &&
                    ( data[offset] != 0xFFU )) /* end of field marker */
                {
                   /* XXX: UNDOCUMENTED
                    */
                    if ( (data[offset] == 0x00U) && ((offset+1U) < data_length) && (data[offset+1U] == 0x0FU) )
                    {
                        offset++;
                    }

                    if ( data[offset] != (uint8_t)0x0F )  /* sync byte */
                    {
                        DIAG_LOG_WARN(CAPTRANS_LogID, ("Invalid sync byte"));
                        status = CAPTRANS_STATUS_NOT_OK;
                    }
                    else
                    {
                        offset++;

                        segment_type   = data[offset++];
                        page_id =  (uint16_t)((uint16_t)data[offset++] << 8U);
                        page_id |= (uint16_t)data[offset++];
                        segment_length = (uint16_t)((uint16_t)data[offset++] << 8U);
                        segment_length |= (uint16_t)data[offset++];

                        DIAG_LOG_INFO(CAPTRANS_LogID, ("page_id %d, segment_type %d, segment_length %d data_length %d",  page_id, segment_type, segment_length, data_length));

                        if ( (offset + segment_length) > data_length )
                        {
                            DIAG_LOG_WARN(CAPTRANS_LogID, ("Invalid segment length"));
                            status = CAPTRANS_STATUS_NOT_OK;
                        }
                        else
                        {
                           /* is this an interesting page ?
                            */
                             DIAG_LOG_INFO(CAPTRANS_LogID, ("page_id %d, aDecoder->page_id %d, aDecoder->anc_page_id %d",  page_id, aDecoder->page_id, aDecoder->anc_page_id));
                            if ( (page_id == aDecoder->page_id) || (page_id == aDecoder->anc_page_id) )
                            {
                                DIAG_LOG_WARN(CAPTRANS_LogID, ("CAPTRANS_DECODE_DVB_DecodeData segment_type 0x%x",segment_type));
                                switch ( segment_type )
                                {
                                case 0x10: /* page composition segment */
                                    status = CAPTRANS_DECODE_DVB_ProcessPageCompositionSegment( aDecoder, &data[offset], segment_length, pts );
                                    break;

                                case 0x11: /* region composition segment */
                                    status = CAPTRANS_DECODE_DVB_ProcessRegionCompositionSegment( aDecoder, &data[offset], segment_length);
                                    break;

                                case 0x12: /* clut definition segment */
                                    status = CAPTRANS_DECODE_DVB_ProcessClutDefinitionSegment( aDecoder, &data[offset], segment_length);
                                    break;

                                case 0x13: /* object data segment */
                                    status = CAPTRANS_DECODE_DVB_ObjectDataSegment( aDecoder, &data[offset], segment_length);
                                    break;

                                case 0x14: /* display definition segment */
                                    status = CAPTRANS_DECODE_DVB_DisplayDefinitionSegment( aDecoder, &data[offset], segment_length);
                                    break;

                                case 0x80: /* end of display set */
                                    status = CAPTRANS_DECODE_DVB_EndOfDisplaySet( aDecoder);
                                    break;

                                default:
                                    /* unknown segment */
                                    break;
                                }

                            }
                            offset += segment_length;
                        }
                    }
                }
            }
        }
        else
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("Invalid aux_data flags %u", aux_data));
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/***************************************************************************/

static CAPTRANS_DECODE_DVB_Region* CAPTRANS_DECODE_DVB_FindRegion(CAPTRANS_DECODE_DVB_Decoder* decoder, uint8_t region_id, bool create )
{
    CAPTRANS_DECODE_DVB_Region*  result = decoder->regions;
    uint8_t r;

    for ( r = 0U; r < decoder->region_count; r++ )
    {
        if (result->id == region_id )
        {
            break;
        }
        result++;
    }
    if (r == decoder->region_count)
    {
        if(create && (r < CAPTRANS_DECODE_DVB_MAX_REGIONS ))
        {
            CAPTRANS_MEMSET( result, 0, sizeof(*result) );
            result->id = region_id;
            decoder->region_count++;
        }
        else
        {
            result = NULL;
        }
    }
    return result;
}

static CAPTRANS_DECODE_DVB_Clut* CAPTRANS_DECODE_DVB_FindClut( CAPTRANS_DECODE_DVB_Decoder* decoder, uint8_t clut_id, bool create )
{
    uint8_t c;
    CAPTRANS_DECODE_DVB_Clut*  result = decoder->cluts;

    for ( c = 0U; c < decoder->clut_count; c++ )
    {
        if (result->id == clut_id)
        {
            break;
        }
        result++;
    }

    if (c == decoder->clut_count)
    {
        if (create && (c < CAPTRANS_DECODE_DVB_MAX_CLUTS ))
        {
            CAPTRANS_DECODE_DVB_ClutInit( result );
            result->id = clut_id;
            decoder->clut_count++;
        }
        else
        {
            result = NULL;
        }
    }

    return result;
}

static CAPTRANS_DECODE_DVB_Object* CAPTRANS_DECODE_DVB_FindObject( CAPTRANS_DECODE_DVB_Decoder* decoder, uint16_t  object_id, bool create )
{
    uint16_t hash = object_id % CAPTRANS_DECODE_DVB_OBJECTS_BUCKETS;
    CAPTRANS_DECODE_DVB_Object  **ppobject;
    CAPTRANS_DECODE_DVB_Object  *pobject;

    ppobject = &decoder->objects[hash];
    pobject = (*ppobject);
    while(pobject != NULL)
    {
        pobject = (*ppobject);
        if (pobject->id == object_id )
        {
            break;
        }

        ppobject = &pobject->next;
        pobject = (*ppobject);
    }

    if ( pobject == NULL )
    {
        if ( create )
        {
            pobject = (CAPTRANS_DECODE_DVB_Object*) CAPTRANS_ALLOC(sizeof(CAPTRANS_DECODE_DVB_Object));
            if ( pobject != NULL )
            {
                CAPTRANS_MEMSET( pobject, 0, sizeof(CAPTRANS_DECODE_DVB_Object) );
                pobject->id = object_id;
                *ppobject = pobject;
            }
        }
    }
    return pobject;
}

/***************************************************************************/

static SYSTEM_STATUS CAPTRANS_DECODE_DVB_ProcessPageCompositionSegment( CAPTRANS_DECODE_DVB_Decoder* decoder,
                              const uint8_t*  data,
                              uint16_t  data_length,
                              ClockValue pts )
{
    int  page_timeout;
    uint8_t page_state;
    uint16_t offset = 0U;
    CAPTRANS_DECODE_DVB_Region*  region;
    uint8_t region_id;
    uint16_t x_pos;
    uint16_t y_pos;
    uint8_t nn;
    uint32_t i;
    CAPTRANS_OUTPUT_Time cue_time;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_DVB_ProcessPageCompositionSegment");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    CAPTRANS_MEMSET(&cue_time, 0, sizeof(cue_time));

    decoder->pts = pts;

    cue_time.pts.high = decoder->pts.high;
    cue_time.pts.low = decoder->pts.low;

    DIAG_LOG_INFO(CAPTRANS_LogID,("CAPTRANS_DECODE_DVB_ProcessPageCompositionSegment: open_cue_count is %d, cue time pts high:low =  %ld:%ld",
        decoder->open_cue_count,cue_time.pts.high,cue_time.pts.low));

    for(i = 0U; i < decoder->open_cue_count; i++)
    {
        (void)CAPTRANS_OUTPUT_setCueEndTime(decoder->open_cue_handle[i], &cue_time);
    }
    if(!SYSTEM_STATUS_IS_OK(decoder->post_cue(decoder->control_handle, CAPTRANS_HANDLE_INVALID)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to updated pending cues in control"));
    }
    decoder->open_cue_count = 0U;

    page_timeout = (int)data[offset++];
    page_state   = (data[offset++] >> 2U) & 3U;

    /* tread acquisition points as new pages */
    decoder->new_page = ((page_state == 2U) || (page_state == 1U));

    /* ignore segments from previous pages
    */
    if (decoder->active || decoder->new_page)
    {
        decoder->active = true;
        if ( decoder->new_page )
        {
            CAPTRANS_DECODE_DVB_PageReset( decoder );

            decoder->active   = true;
            decoder->new_page = true;
        }
        else
        {
            /* make all regions invisible by default
            */

            for ( nn = 0U; nn < decoder->region_count; nn++ )
            {
                decoder->regions[nn].visible = false;
            }
        }

        decoder->timeout = page_timeout;

        while((offset + 6U) <= data_length)
        {
            region_id = data[offset++];
            offset++;

            x_pos  = (uint16_t)((uint16_t)data[offset++] << 8U);
            x_pos |= (uint16_t)data[offset++];
            y_pos  = (uint16_t)((uint16_t)data[offset++] << 8U);
            y_pos |= (uint16_t)data[offset++];

            region = CAPTRANS_DECODE_DVB_FindRegion( decoder, region_id, decoder->new_page );
            if ( region != NULL )
            {
                region->pos_x   = x_pos;
                region->pos_y   = y_pos;
                region->visible = true;
            }
        }
    }
    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, CAPTRANS_STATUS_OK);
    return CAPTRANS_STATUS_OK;
}


static SYSTEM_STATUS CAPTRANS_DECODE_DVB_ProcessRegionCompositionSegment( CAPTRANS_DECODE_DVB_Decoder*           decoder,
                              const uint8_t*  data,
                              const uint16_t  data_length )
{
    uint16_t offset = 0U;
    uint16_t offset0;
    uint8_t obj_type;
    uint8_t region_id;
    bool fill_flag;
    uint32_t obj_count;
    uint16_t region_width;
    uint16_t region_height;
    uint32_t pixsize;
    CAPTRANS_DECODE_DVB_Region*        region;
    CAPTRANS_DECODE_DVB_RegionObject*  object;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_DVB_ProcessRegionCompositionSegment");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if ( decoder->active )
    {
        region_id = data[offset++];
        fill_flag = (((data[offset++] >> 3U) & 1U) == 1U);

        region_width   = (uint16_t)((uint16_t)data[offset++] << 8U);
        region_width  |= (uint16_t)data[offset++];
        region_height  = (uint16_t)((uint16_t)data[offset++] << 8U);
        region_height |= (uint16_t)data[offset++];

        region = CAPTRANS_DECODE_DVB_FindRegion( decoder, region_id, decoder->new_page );
        if ( region != NULL )
        {
            if ( decoder->new_page )
            {

                region->compatibility = (data[offset] >> 5U) & 0x07U;
                region->depth         = (data[offset] >> 2U) & 0x07U;
                region->width         = region_width;
                region->height        = region_height;

                switch ( region->depth )
                {
                    case 1U: /* 2-bit region */
                    region->codepix = ((uint8_t)data[offset + 3U] >> 2U) & 0x03U;
                    break;

                    case 2U: /* 4-bit region */
                    region->codepix = ((uint8_t)data[offset + 3U] >> 4U) & 0x0FU;
                    break;

                    case 3U: /* 8-bit region */
                    region->codepix = data[offset + 2U];
                    break;

                    default:
                    break;
                }
                pixsize = (uint32_t)region->width * (uint32_t)region->height;

                if(region->data != NULL)
                {
                    (void)CAPTRANS_FREE(region->data);
                }
                if(pixsize > 0U)
                {
                    region->data = (uint8_t*)CAPTRANS_ALLOC(pixsize);
                }
                else
                {
                    region->data = NULL;
                }
            }
            region->clut_id = data[offset + 1U];
            region->fill    = fill_flag;

            offset += 4U;

            /* count the number of object described in the segment
            */
            obj_count = 0U;
            offset0 = offset;
            while((offset+6U) <= data_length)
            {
                obj_type = (uint8_t)(data[offset + 2U] >> 6U) & 0x03U;
                offset += 6U;

                if ( (obj_type == 1U) || (obj_type == 2U) )
                {
                    offset += 2U;
                }

                obj_count++;
            }
            offset = offset0;

            /* allocate them
            */
            region->objects      = NULL;
            region->object_count = 0U;
            if(obj_count > 0U)
            {
                region->objects = CAPTRANS_ALLOC(obj_count * sizeof(CAPTRANS_DECODE_DVB_RegionObject));
                if (region->objects != NULL)
                {
                    region->object_count = obj_count;
                    object = region->objects;
                    /* read the objects
                    */
                    while( (offset+6U) <= data_length )
                    {
                        object->id        = (uint16_t)((uint16_t)data[offset++] << 8U);
                        object->id       |= (uint16_t)data[offset++];
                        object->type      = (data[offset] >> 6U) & 0x03U;
                        object->provider  = (data[offset] >> 4U) & 0x03U;
                        object->x_pos     = (uint16_t)((uint16_t)data[offset++] << 8U) & 0xF00U;
                        object->x_pos    |= (uint16_t)data[offset++];
                        object->y_pos     = (uint16_t)((uint16_t)data[offset++] << 8U) & 0xF00U;
                        object->y_pos    |= (uint16_t)data[offset++];

                        if ( (object->type == 1U) || (object->type == 2U) )
                        {
                            object->foreground = data[offset++];
                            object->background = data[offset++];
                        }
                        object++;
                    }
                }
            }
            else
            {
                region->objects = NULL;
            }
        }
    }
    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, CAPTRANS_STATUS_OK);
    return CAPTRANS_STATUS_OK;
}


static SYSTEM_STATUS CAPTRANS_DECODE_DVB_ProcessClutDefinitionSegment( CAPTRANS_DECODE_DVB_Decoder* decoder,
                                  const uint8_t* data,
                                  uint16_t data_length)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    uint16_t offset = 0U;
    uint8_t clut_id;
    CAPTRANS_DECODE_DVB_Clut*  clut;
    uint8_t entry_id;
    uint8_t flags;
    uint16_t range;
    CAPTRANS_UTILS_ClutEntry*  entry;
    uint8_t  y;
    uint8_t  cb;
    uint8_t  cr;
    uint8_t  t;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_DVB_ProcessClutDefinitionSegment");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if ( decoder->active )
    {
        clut_id = data[offset++];
        offset++;
        clut    = CAPTRANS_DECODE_DVB_FindClut( decoder, clut_id, true );
        if ( clut == NULL )
        {
            status = CAPTRANS_STATUS_NOT_OK;
        }
        else
        {
            while ( offset < data_length )
            {
                entry_id = data[offset++];
                flags    = data[offset++];

                if ( flags & 0x80U )
                {
                    entry = clut->entries_2;
                    range = 4U;
                }
                else if ( flags & 0x40U )
                {
                    entry = clut->entries_4;
                    range = 16U;
                }
                else if ( flags & 0x20U )
                {
                    entry = clut->entries_8;
                    range = 256U;
                }
                else
                {
                    entry = (CAPTRANS_UTILS_ClutEntry*)NULL;
                    range = 0U;
                }
                /* ignore invalid entry ids
                */
                if ( entry_id >= range )
                {
                    if ( flags & 1U )
                    {
                        offset += 4U;
                    }
                    else
                    {
                        offset += 2U;
                    }
                }
                else
                {
                    if ( flags & 1U )
                    {
                        y  = data[offset++];
                        cr = data[offset++];
                        cb = data[offset++];
                        t  = data[offset++];
                    }
                    else
                    {
                        /* data[offset  ] = yyyyyyrr
                        *  data[offset+1] = rrbbbbtt
                        */

                        y   = (uint8_t)(data[offset] >> 2U) & 0x3FU;
                        cr  = ((uint8_t)(data[offset++] << 2U) & 0x0CU);
                        cr |= ((uint8_t)(data[offset] >> 6U) & 0x03U);
                        cb  = (uint8_t)(data[offset] >> 2U) & 0x0FU;
                        t   = data[offset++] & 0x03U;

                        y = (uint8_t)(y << 2U);
                        cr = (uint8_t)(cr << 4U);
                        cb = (uint8_t)(cb << 4U);
                        t = (uint8_t)(t << 6U);
                    }

                    /* compute gamma-corrected RGBA values*/
                    if(entry != NULL)
                    {
                        entry += entry_id;

                        if ( y == 0U )
                        {
                            (*entry)[0] = 0x00U;
                            (*entry)[1] = 0x00U;
                            (*entry)[2] = 0x00U;
                            (*entry)[3] = 0x00U;
                        }
                        else
                        {
                            /* r = y + 1.370705*(cr-128);
                             * g = y - 0.698001*(cr-128) - 0.337633*(cb-128);
                             * b = y + 1.732446*(cb-128);
                             */
                            int32_t r_int = (int32_t)y + ((128 + (351*((int32_t)cr - 128)))/256);
                            int32_t g_int = ((int32_t)y - ((128 + (179*((int32_t)cr - 128)))/256)) - ((128 + (86*((int32_t)cb - 128)))/256);
                            int32_t b_int = (int32_t)y + ((128 + (443*((int32_t)cb - 128)))/256);


                            (*entry)[0] = (uint8_t)r_int;
                            if ( r_int < 0 )
                            {
                                (*entry)[0] = 0x00U;
                            }
                            if ( r_int > 255 )
                            {
                                (*entry)[0] = 0xFFU;
                            }

                            (*entry)[1] = (uint8_t)g_int;
                            if ( g_int < 0 )
                            {
                                (*entry)[1] = 0x00U;
                            }
                            if ( g_int > 255 )
                            {
                                (*entry)[1] = 0xFFU;
                            }

                            (*entry)[2] = (uint8_t)b_int;
                            if ( b_int < 0 )
                            {
                                (*entry)[2] = 0x00U;
                            }
                            if ( b_int > 255 )
                            {
                                (*entry)[2] = 0xFFU;
                            }

                            (*entry)[3] = 0xFFU - t;
                        }
                    }
                }
            }
        }
    }
    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

static SYSTEM_STATUS CAPTRANS_DECODE_DVB_ObjectDataSegment( CAPTRANS_DECODE_DVB_Decoder*           decoder,
                                  const uint8_t*  data,
                                  uint16_t data_length )
{
    uint16_t offset = 0U;
    uint16_t obj_id;
    uint8_t obj_coding;
    bool no_modify;
    CAPTRANS_DECODE_DVB_Object* object;
    uint8_t count;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_DVB_ObjectDataSegment");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    obj_id      = (uint16_t)((uint16_t)data[offset++] << 8U);
    obj_id     |= (uint16_t)data[offset++];
    obj_coding  = (uint8_t)(data[offset] >> 2U) & 3U;
    no_modify   = (((uint8_t)(data[offset++] >> 1U) & 1U) == 1U);

    object = CAPTRANS_DECODE_DVB_FindObject( decoder, obj_id, true );

    if ( object != NULL )
    {
        object->no_modify  = no_modify;
        object->coding     = obj_coding;
        if(object->data != NULL)
        {
            (void)CAPTRANS_FREE(object->data);
        }
        object->data   = NULL;
        object->top_len = 0U;
        object->bot_len = 0U;
        object->data_len = 0U;

        switch ( obj_coding )
        {
        case 0x00U:   /* pixel data */
            {
                object->top_len  = (uint16_t)((uint16_t)data[offset++] << 8U);
                object->top_len |= (uint16_t)data[offset++];
                object->bot_len  = (uint16_t)((uint16_t)data[offset++] << 8U);
                object->bot_len |= (uint16_t)data[offset++];
                object->data_len = (uint32_t)object->top_len+(uint32_t)object->bot_len;

                object->data  = (uint8_t*)CAPTRANS_ALLOC(object->data_len);
                if ( object->data  != NULL )
                {
                    CAPTRANS_MEMCPY( object->data, &data[offset], (size_t)object->data_len);
                }

            }
            break;

        case 0x01U:  /* character strings */
            {
                count  = data[offset++];

                object->data_len = 2U*(uint32_t)count;

                object->data = (uint8_t*)CAPTRANS_ALLOC(object->data_len);
                if ( object->data != NULL )
                {
                    CAPTRANS_MEMCPY( object->data, &data[offset], (size_t)object->data_len);
                }
            }
            break;

        default:
            break;
        }
    }
    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, CAPTRANS_STATUS_OK);
    return CAPTRANS_STATUS_OK;
}


static SYSTEM_STATUS CAPTRANS_DECODE_DVB_DisplayDefinitionSegment( CAPTRANS_DECODE_DVB_Decoder*           decoder,
                                  const uint8_t*  data,
                                  uint16_t data_length )
{
    uint16_t offset = 0U;
    uint16_t display_width;
    uint16_t display_height;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_DVB_DisplayDefinitionSegment");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    offset++; /* Dont need dds_version_number or display window flag */
    display_width  = (uint16_t)((uint16_t)data[offset++] << 8U);
    display_width |= (uint16_t)data[offset++];
    display_height  = (uint16_t)((uint16_t)data[offset++] << 8U);
    display_height |= (uint16_t)data[offset++];
    /* ignore display window */

    decoder->default_region.width = display_width;
    decoder->default_region.height = display_height;
    (void)CAPTRANS_OUTPUT_setRegionAttributes(decoder->default_region_handle, &decoder->default_region);

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, CAPTRANS_STATUS_OK);
    return CAPTRANS_STATUS_OK;
}


static SYSTEM_STATUS CAPTRANS_DECODE_DVB_EndOfDisplaySet(CAPTRANS_DECODE_DVB_Decoder* decoder)
{
    CAPTRANS_DECODE_DVB_Region*  region;
    CAPTRANS_DECODE_DVB_Clut*    clut;
    CAPTRANS_DECODE_DVB_Object*  object;
    uint8_t  r;
    uint32_t count;
    CAPTRANS_UTILS_ChunkList chunk_list;
    CAPTRANS_OUTPUT_CueHandle cue_handle;
    CAPTRANS_OUTPUT_ATTRIBUTE_Cue cue_attr;
    CAPTRANS_OUTPUT_RegionHandle region_handle;
    CAPTRANS_OUTPUT_ATTRIBUTE_Region region_attr;
    CAPTRANS_OUTPUT_Time cue_time;
    uint8_t region_id[32];

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_DVB_EndOfDisplaySet");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_DECODE_DVB_EndOfDisplaySet: Page contains %u regions", decoder->region_count));

    CAPTRANS_MEMSET(&cue_time, 0, sizeof(cue_time));

    for ( r = 0U; r < decoder->region_count; r++ )
    {
        region = &decoder->regions[r];
        /* only prepare visible regions with data
        */

        if ( region->visible && (region->data != NULL) )
        {
            clut = CAPTRANS_DECODE_DVB_FindClut( decoder, region->clut_id, false );

            if ( clut != NULL ) /*continue; */
            {

                /* do we need to fill the region ?
                */
                if ( region->fill )
                {
                    int  pixcode = (int)region->codepix;

                    CAPTRANS_MEMSET( region->data, pixcode, (size_t)region->width*(size_t)region->height );
                }

                /* trace objects within the region
                */
                for (count = 0U; count < region->object_count; count++ )
                {

                    object = CAPTRANS_DECODE_DVB_FindObject(decoder, region->objects[count].id, false);
                    if ( object != NULL )
                    {
                        switch ( region->objects[count].type )
                        {
                        case 0U:
                            CAPTRANS_DECODE_DVB_DrawObject( decoder, region, object, region->objects[count].x_pos, region->objects[count].y_pos );

                            break;

                        /* don't know how to handle characters and strings for now !!
                        */

                        default:
                            break;
                        }
                    }
                }

                CAPTRANS_UTILS_ChunkListInit(&chunk_list, 0x1000U, p_captrans_mem_pool_handle);

                if(region->depth == 1U)
                {
                    (void)CAPTRANS_UTILS_PNGEncodeBase64(&chunk_list, region->data, (const CAPTRANS_UTILS_ClutEntry*)clut->entries_2, 4U, region->width, region->height);
                }
                else if(region->depth == 2U)
                {
                    (void)CAPTRANS_UTILS_PNGEncodeBase64(&chunk_list, region->data, (const CAPTRANS_UTILS_ClutEntry*)clut->entries_4, 16U, region->width, region->height);
                }
                else
                {
                    (void)CAPTRANS_UTILS_PNGEncodeBase64(&chunk_list, region->data, (const CAPTRANS_UTILS_ClutEntry*)clut->entries_8, 256U, region->width, region->height);
                }
                (void)snprintf((char*)region_id, sizeof(region_id), "region%08X", decoder->next_region_id);
                decoder->next_region_id++;

                CAPTRANS_MEMSET(&region_attr, 0, sizeof(region_attr));
                region_attr.style_handle = CAPTRANS_HANDLE_INVALID;
                region_attr.region_id = region_id;
                region_attr.width = region->width;
                region_attr.height = region->height;
                region_attr.regionAnchorX = 0U;
                region_attr.regionAnchorY = 0U;
                region_attr.regionViewportAnchorX = region->pos_x;
                region_attr.regionViewportAnchorY = region->pos_y;
                (void)CAPTRANS_OUTPUT_addRegion(decoder->output_handle, &region_handle);
                (void)CAPTRANS_OUTPUT_setRegionAttributes(region_handle, &region_attr);
                (void)CAPTRANS_OUTPUT_setRegionImageFromChunkList(region_handle, &chunk_list);

                CAPTRANS_MEMSET(&cue_attr, 0, sizeof(cue_attr));
                (void)CAPTRANS_OUTPUT_addCue(decoder->output_handle, &cue_attr, &cue_handle);
                (void)CAPTRANS_OUTPUT_setCueInRegion(cue_handle, region_handle);

                cue_time.pts.high = decoder->pts.high;
                cue_time.pts.low = decoder->pts.low;

                (void)CAPTRANS_OUTPUT_setCueStartTime(cue_handle, &cue_time);
                if(decoder->open_cue_count < CAPTRANS_DECODE_DVB_MAX_REGIONS)
                {
                    decoder->open_cue_handle[decoder->open_cue_count++] = cue_handle;
                }
                (void)decoder->post_cue(decoder->control_handle, cue_handle);

                (void)CAPTRANS_OUTPUT_removeRegion(region_handle);
                CAPTRANS_UTILS_ChunkListFreeChunks(&chunk_list);
            }
            else
            {
                DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to find CLUT %u", region->clut_id));
            }
        }
    }

    /* Ask CONTROL to process pending caption cue */
    (void)decoder->post_cue(decoder->control_handle, CAPTRANS_HANDLE_INVALID);

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, CAPTRANS_STATUS_OK);
    return CAPTRANS_STATUS_OK;
}


static void CAPTRANS_DECODE_DVB_ClutInit( CAPTRANS_DECODE_DVB_Clut*  clut )
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_DVB_ClutInit");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    CAPTRANS_MEMSET( clut, 0, sizeof(*clut) );

    /* fill the 8-bit entries
    */
    CAPTRANS_MEMCPY(clut->entries_2, default_2, sizeof(clut->entries_2));

    /* fill the 8-bit entries
    */
    CAPTRANS_MEMCPY(clut->entries_4, default_4, sizeof(clut->entries_2));

    /* fill the 8-bit entries
    */
    CAPTRANS_MEMCPY(clut->entries_8, default_8, sizeof(clut->entries_8));

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}


static void CAPTRANS_DECODE_DVB_PageReset( CAPTRANS_DECODE_DVB_Decoder* decoder )
{
    uint8_t nn;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_DVB_PageReset");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    decoder->active   = false;
    decoder->new_page = false;

    for ( nn = 0U; nn < decoder->region_count; nn++)
    {
        if(decoder->regions[nn].objects != NULL)
        {
            (void)CAPTRANS_FREE(decoder->regions[nn].objects);
            decoder->regions[nn].objects = NULL;
        }
        if(decoder->regions[nn].data != NULL)
        {
            (void)CAPTRANS_FREE(decoder->regions[nn].data);
            decoder->regions[nn].data = NULL;
        }
    }

    for ( nn = 0U; nn < CAPTRANS_DECODE_DVB_OBJECTS_BUCKETS; nn++ )
    {
        if(decoder->objects[nn] != NULL)
        {
            if(decoder->objects[nn]->data != NULL)
            {
                (void)CAPTRANS_FREE(decoder->objects[nn]->data);
                decoder->objects[nn]->data = NULL;
            }
            (void)CAPTRANS_FREE(decoder->objects[nn]);
            decoder->objects[nn] = NULL;
        }
    }

    decoder->region_count = 0U;
    decoder->clut_count   = 0U;
    decoder->timeout      = -1;

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}


static void CAPTRANS_DECODE_DVB_DrawObject( const CAPTRANS_DECODE_DVB_Decoder* decoder,
                        CAPTRANS_DECODE_DVB_Region* region,
                        const CAPTRANS_DECODE_DVB_Object* object,
                        uint16_t x0,
                        uint16_t y0 )
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_DVB_DrawObject");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    if (object == NULL)
    {
        return;
    }
    if ( object->coding == 0U )
    {
        /* Top Field */
        CAPTRANS_DECODE_DVB_DrawObjectWriterInit(region, x0, y0);

        CAPTRANS_DECODE_DVB_DrawObjectPixelData( region, object->data, object->top_len );

        /* Bottom Field */
        CAPTRANS_DECODE_DVB_DrawObjectWriterInit(region, x0, y0+1U);

        if ( object->bot_len != 0U )
        {
            CAPTRANS_DECODE_DVB_DrawObjectPixelData( region, &object->data[object->top_len], object->bot_len);
        }
        else
        {
            /* If bottom field length is zero repeat top filed */
            CAPTRANS_DECODE_DVB_DrawObjectPixelData( region, object->data, object->top_len );
        }
    }
    region = region;

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}


static bool CAPTRANS_DECODE_DVB_DrawObjectPixelData_2bit(
                        CAPTRANS_DECODE_DVB_BitReader * reader,
                        CAPTRANS_DECODE_DVB_Region* region)
{
    bool code_error = false;
    bool end_of_string = false;
    uint8_t code;
    uint16_t run_length;
    uint8_t colour;

    do
    {
        code = CAPTRANS_DECODE_DVB_BitReader_Get( reader, 2U, &code_error );

        if ( code != 0x0U )
        {
            CAPTRANS_DECODE_DVB_DrawObjectWriterRun( region, 2U, code, 1U);
        }
        else
        {
            code = CAPTRANS_DECODE_DVB_BitReader_Get( reader, 2U, &code_error );

            if ( code == 0x1U )
            {
                CAPTRANS_DECODE_DVB_DrawObjectWriterRun( region, 2U, 0U, 1U);
            }
            else if ( code >= 0x2U )
            {
                run_length = (uint16_t)(((uint16_t)code & 1U) << 2U);
                run_length |= CAPTRANS_DECODE_DVB_BitReader_Get( reader, 2U, &code_error );
                run_length += 3U;

                colour  = CAPTRANS_DECODE_DVB_BitReader_Get( reader, 2U, &code_error );

                CAPTRANS_DECODE_DVB_DrawObjectWriterRun( region, 2U, colour, run_length);
            }
            else /* if(code == 0x0U) */
            {
                code = CAPTRANS_DECODE_DVB_BitReader_Get( reader, 2U, &code_error );

                if(code == 0x0U)
                {
                    end_of_string = true;
                }
                else if ( code == 0x1U )
                {
                    CAPTRANS_DECODE_DVB_DrawObjectWriterRun( region, 2U, 0U, 2U);
                }
                else if ( code == 0x2U )
                {
                    run_length  = (uint16_t)((uint16_t)CAPTRANS_DECODE_DVB_BitReader_Get( reader, 2U, &code_error ) << 2U);
                    run_length |= (uint16_t)CAPTRANS_DECODE_DVB_BitReader_Get( reader, 2U, &code_error );
                    run_length += 12U;

                    colour  =  CAPTRANS_DECODE_DVB_BitReader_Get( reader, 2U, &code_error ) ;
                    CAPTRANS_DECODE_DVB_DrawObjectWriterRun( region, 2U, colour, run_length);
                }
                else /*if ( code == 0x3U )*/
                {
                    run_length  = (uint16_t)((uint16_t)CAPTRANS_DECODE_DVB_BitReader_Get( reader, 2U, &code_error ) << 6U);
                    run_length |= (uint16_t)((uint16_t)CAPTRANS_DECODE_DVB_BitReader_Get( reader, 2U, &code_error ) << 4U);
                    run_length |= (uint16_t)((uint16_t)CAPTRANS_DECODE_DVB_BitReader_Get( reader, 2U, &code_error ) << 2U);
                    run_length |= (uint16_t)((uint16_t)CAPTRANS_DECODE_DVB_BitReader_Get( reader, 2U, &code_error ));
                    run_length += 29U;

                    colour  = CAPTRANS_DECODE_DVB_BitReader_Get( reader, 2U, &code_error );
                    CAPTRANS_DECODE_DVB_DrawObjectWriterRun( region, 2U, colour, run_length);
                }
            }
        }
    }while(!end_of_string && !code_error);

    return code_error;
}

static bool CAPTRANS_DECODE_DVB_DrawObjectPixelData_4bit(
                        CAPTRANS_DECODE_DVB_BitReader * reader,
                        CAPTRANS_DECODE_DVB_Region* region)
{
    bool code_error = false;
    bool end_of_string = false;
    uint8_t code;
    uint16_t run_length;
    uint8_t colour;

    do
    {
        code = CAPTRANS_DECODE_DVB_BitReader_Get( reader, 4U, &code_error );

        if ( code != 0x0U )
        {
            CAPTRANS_DECODE_DVB_DrawObjectWriterRun( region, 4U, code, 1U);
        }
        else
        {
            code = CAPTRANS_DECODE_DVB_BitReader_Get( reader, 4U, &code_error );

            if ( code == 0x0U )
            {
                end_of_string = true;
            }
            else if (code < 0x8U)
            {
                run_length = code;
                run_length += 2U;
                CAPTRANS_DECODE_DVB_DrawObjectWriterRun( region, 4U, 0U, run_length );
            }
            else if (code < 0xCU)
            {
                run_length = (uint16_t)code & 3U;
                run_length += 4U;
                colour = CAPTRANS_DECODE_DVB_BitReader_Get( reader, 4U, &code_error );
                CAPTRANS_DECODE_DVB_DrawObjectWriterRun( region, 4U, colour, run_length );
            }
            else if ( code == 0xCU )
            {
                CAPTRANS_DECODE_DVB_DrawObjectWriterRun( region, 4U, 0U, 1U);
            }
            else if ( code == 0xDU )
            {
                CAPTRANS_DECODE_DVB_DrawObjectWriterRun( region, 4U, 0U, 2U);
            }
            else if ( code == 0xEU )
            {
                run_length = CAPTRANS_DECODE_DVB_BitReader_Get( reader, 4U, &code_error );
                run_length += 9U;
                colour  = CAPTRANS_DECODE_DVB_BitReader_Get( reader, 4U, &code_error );
                CAPTRANS_DECODE_DVB_DrawObjectWriterRun( region, 4U, colour, run_length );
            }
            else /* if(code == 0xFU) */
            {
                run_length = (uint16_t)((uint16_t)CAPTRANS_DECODE_DVB_BitReader_Get(reader, 4U, &code_error) << 4U);
                run_length |= (uint16_t)CAPTRANS_DECODE_DVB_BitReader_Get(reader, 4U, &code_error);
                run_length += 25U;

                colour  = CAPTRANS_DECODE_DVB_BitReader_Get(reader, 4U, &code_error);
                CAPTRANS_DECODE_DVB_DrawObjectWriterRun( region, 4U, colour, run_length );
            }
        }
    }while(!end_of_string && !code_error);

    return code_error;
}

static bool CAPTRANS_DECODE_DVB_DrawObjectPixelData_8bit(
                        CAPTRANS_DECODE_DVB_BitReader * reader,
                        CAPTRANS_DECODE_DVB_Region* region)
{
    bool code_error = false;
    bool end_of_string = false;
    uint8_t code;
    uint16_t run_length;
    uint8_t colour;

    do
    {
        code = CAPTRANS_DECODE_DVB_BitReader_Get( reader, 8U, &code_error );

        if ( code != 0x0U )
        {
            run_length = 1U;
            colour = code;
            CAPTRANS_DECODE_DVB_DrawObjectWriterRun( region, 8U, colour, run_length );
        }
        else
        {
            code = CAPTRANS_DECODE_DVB_BitReader_Get( reader, 8U, &code_error );

            if ( code == 0x0U )
            {
                end_of_string = true;
            }
            else
            {
                run_length = (uint16_t)code & 0x7FU;
                colour = 0U;

                if ( code & 0x80U )
                {
                    colour = CAPTRANS_DECODE_DVB_BitReader_Get( reader, 8U, &code_error );
                }
                CAPTRANS_DECODE_DVB_DrawObjectWriterRun( region, 8U, colour, run_length );
            }
        }
    }while(!end_of_string && !code_error);

    return code_error;
}


static void CAPTRANS_DECODE_DVB_DrawObjectPixelData(
                        CAPTRANS_DECODE_DVB_Region* region,
                        const uint8_t*  data,
                        uint16_t  data_len)
{
    CAPTRANS_DECODE_DVB_BitReader  reader;
    bool code_error = false;
    uint8_t data_type;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_DVB_DrawObjectPixelData");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    CAPTRANS_DECODE_DVB_BitReader_Init( &reader, data, data_len);

    while(!code_error && (reader.offset < reader.data_length))
    {
        CAPTRANS_DECODE_DVB_BitReader_Align( &reader);
        data_type = CAPTRANS_DECODE_DVB_BitReader_Get( &reader, 8U, &code_error );

        switch ( data_type )
        {
        case 0x10U: /* 2-bit/pixel code string */
            code_error = CAPTRANS_DECODE_DVB_DrawObjectPixelData_2bit(&reader, region);
            break;

        case 0x11U: /* 4-bit/pixel code string */
            code_error = CAPTRANS_DECODE_DVB_DrawObjectPixelData_4bit(&reader, region);
            break;

        case 0x12U: /* 8-bit/pixel code string */
            code_error = CAPTRANS_DECODE_DVB_DrawObjectPixelData_8bit(&reader, region);
            break;

        case 0x20U: /* 2-to-4 map table data */
            region->map_24[0U] = (((uint8_t)reader.data[reader.offset] >> 4U) & 0x0FU);
            region->map_24[1U] = (reader.data[reader.offset++] & 0x0FU);
            region->map_24[2U] = (((uint8_t)reader.data[reader.offset] >> 4U) & 0x0FU);
            region->map_24[3U] = (reader.data[reader.offset++] & 0x0FU);
            break;

        case 0x21U: /* 2-to-8 map table data */
            CAPTRANS_MEMCPY( region->map_28, &reader.data[reader.offset], sizeof(region->map_28) );
            reader.offset += 4U;
            break;

        case 0x22U: /* 4-to-8 map table data */
            CAPTRANS_MEMCPY( region->map_48, &reader.data[reader.offset], sizeof(region->map_48) );
            reader.offset += 16U;
            break;

        case 0xF0U: /* end of line */
            CAPTRANS_DECODE_DVB_DrawObjectWriterNewLine( region );
            break;

        default:
            break;
        }
    }
    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, 0U);
}


/*
 *  A Data reader that can grab 2, 4 or 8 bit words from
 *  the input stream
 *
 */
static void CAPTRANS_DECODE_DVB_BitReader_Init( CAPTRANS_DECODE_DVB_BitReader* reader,
                 const uint8_t*  data,
                 uint16_t data_length )
{
    reader->data            = data;
    reader->data_length     = data_length;
    reader->offset          = 0U;
    reader->current_bits    = 0U;
    reader->bits_available  = 0U;
}


static void CAPTRANS_DECODE_DVB_BitReader_Align(CAPTRANS_DECODE_DVB_BitReader*  reader)
{
    reader->current_bits   = 0U;
    reader->bits_available = 0U;
}

static uint8_t CAPTRANS_DECODE_DVB_BitReader_Get( CAPTRANS_DECODE_DVB_BitReader*  reader, uint8_t bits, bool *code_error  )
{
    uint8_t ret;
    uint8_t mask = 0xFFU >> (8U - bits);

    if ( reader->bits_available == 0U )
    {
        reader->current_bits   = reader->data[reader->offset++];
        reader->bits_available = 8U;
        if (reader->offset >= reader->data_length)
        {
            *code_error = true;
        }
    }

    if(reader->bits_available >= bits)
    {
        reader->bits_available -= bits;
        ret = (((uint8_t)(reader->current_bits >> reader->bits_available)) & mask);
    }
    else
    {
        bits -= reader->bits_available;
        ret = (((uint8_t)(reader->current_bits << bits)));
        reader->current_bits   = reader->data[reader->offset++];
        reader->bits_available = 8U;
        if (reader->offset >= reader->data_length)
        {
            *code_error = true;
        }
        reader->bits_available -= bits;
        ret |= (((uint8_t)(reader->current_bits >> reader->bits_available)) & mask);
    }
    return ret;
}

/*
 *  A pixel region that supports 2, 4 and 8 bit depths
 *  as well as automatic conversions
 *
 */

static void CAPTRANS_DECODE_DVB_DrawObjectWriterInit(CAPTRANS_DECODE_DVB_Region* region,
                 uint16_t x0,
                 uint16_t y0
                 )
{
    region->current_x_origin = x0;
    region->current_y_origin = y0;
    region->current_x = region->current_x_origin;
    region->current_y = region->current_y_origin;
    region->error = false;
    region->current_pix = NULL;
    region->current_line = region->data + (region->current_y*region->width);

    /* fill the 2-4 map
    */
    CAPTRANS_MEMCPY( region->map_24, default_24, sizeof(region->map_24) );

    /* fill the 2-8 map
    */
    CAPTRANS_MEMCPY( region->map_28, default_28, sizeof(region->map_28) );

    /* fill the 4-8 map
    */
    CAPTRANS_MEMCPY( region->map_48, default_48, sizeof(region->map_48) );

    if ( (region->current_x_origin >= region->width) || (region->current_y_origin > region->height) )
    {
        region->error = true;
    }
}


static void CAPTRANS_DECODE_DVB_DrawObjectWriterNewLine(CAPTRANS_DECODE_DVB_Region* region)
{
    region->error = false;

    region->current_x = region->current_x_origin;
    region->current_y+=2U;

    if ( (region->current_x >= region->width)  ||
        (region->current_y >= region->height) )
    {
        region->error = true;
        return;
    }

    region->current_line += 2U*region->width;
}


static void CAPTRANS_DECODE_DVB_DrawObjectWriterRun(CAPTRANS_DECODE_DVB_Region* region,
                                                    uint8_t code_bits,
                                                    uint8_t code,
                                                    uint16_t count)
{
    uint16_t avail = (region->current_y < region->height) ? region->width - region->current_x : 0U;
    uint8_t  entry = 0U;

    if (count > avail )
    {
        count         = avail;
        region->error = true;
    }
    else
    {
        if(code_bits == 2U)
        {
            switch(region->depth)
            {
                case 1U:
                    entry = code & 0x3U;
                    break;

                case 2U:
                    entry = region->map_24[code & 0x3U];
                    break;

                case 3U:
                    entry = region->map_28[code & 0x3U];
                    break;

                default:
                    break;
            }
        }
        else if(code_bits == 4U)
        {
            switch(region->depth)
            {
                case 2U:
                    entry = code & 0xFU;
                    break;

                case 3U:
                    entry = region->map_48[code & 0xFU];
                    break;

                default:
                    break;
            }
        }
        else
        {
            switch(region->depth)
            {
                case 3U:
                    entry = code;
                    break;

                default:
                    break;
            }
        }

        CAPTRANS_MEMSET(&region->current_line[region->current_x], (int)entry, (size_t)count);
        region->current_x += count;
    }
}

SYSTEM_STATUS CAPTRANS_DECODE_DVB_ResetCueCount(CAPTRANS_DECODER_Handle decoder_handle)
{
    CAPTRANS_DECODE_DVB_Decoder *aDecoder;
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_DECODE_DVB_ResetCueCount");

    DIAG_LOG_INFO(CAPTRANS_LogID, ("CAPTRANS_DECODE_DVB_ResetCueCount: decoder_handle %d", decoder_handle));

    status = SYSTEMUTIL_HDL_GetObject(decoder_handle,(void**)&aDecoder);
    if(!SYSTEM_STATUS_IS_OK(status) || (aDecoder == NULL))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to get decoder from handle"));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        DIAG_LOG_INFO(CAPTRANS_LogID, ("Reset Cue Count"));
        CAPTRANS_DECODE_DVB_PageReset(aDecoder);
        aDecoder->open_cue_count = 0U;
    }
    return status;
}

