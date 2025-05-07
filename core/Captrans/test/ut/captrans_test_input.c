/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include "captrans_test_internal.h"

#define CAPTRANS_TEST_NUM_CAPTRANS_JOBS       (5U)
#define CAPTRANS_TEST_NUM_DELIVER_JOBS       (5U)
#define CAPTRANS_TEST_MAX_NUM_PACKETS        (12U)
#define CAPTRANS_TEST_MAX_LINES_PER_FRAME    (3U)
#define CAPTRANS_TEST_INDEX_FIRST     (1U)
#define CAPTRANS_TEST_INDEX_SECOND    (2U)


typedef struct
{
    CAPTRANS_INPUT_FLAGS aux_data;
    uint32_t data_length;
    uint32_t pts_low;     /* PTS is actually 5 bytes but just compare lowest 4 */
    uint8_t * data;
} CAPTRANS_TEST_EXPECTED_PACKET_DATA;


static MPM_ESDECODE_STREAM_HANDLE f_stream_handle = 1U;
static CAPTRANS_Handle f_client_handle = 1001U;
static sem_t f_test_sem;
static uint32_t f_num_callbacks = 0U;

static uint32_t f_num_valid_packets_client = 0U;
static uint32_t f_num_invalid_packets_client = 0U;
static CAPTRANS_TEST_EXPECTED_PACKET_DATA f_received_packet_data[CAPTRANS_TEST_MAX_NUM_PACKETS];

static MPM_ESDECODE_COMPONENT_HANDLE f_comp_handle = SVM_CAPTRANS_ESDECODE_COMP_HANDLE_INVALID;

/*****************************************************************************/
/**                                                                         **/
/**                                Test Data                                **/
/**                                                                         **/
/*****************************************************************************/

/* Note add further streams with extended syncing problems, etc.*/

/* A note on PTS construction :
   The PTS consists of 33 bits with 3 additional marker bits inserted at positions
   0, 16 and 32. The CAPTRANS code compares the PTS with the STC in order to decide
   whether to insert a given block of frame data. The STC is hard coded to an
   absolute value of 22500 which correspond to 250ms as 1ms = 90 PTS units. In
   order to test the cases in which CAPTRANS discards data as expired, displays data
   immediately and displays data after waiting for an appropriate delay, we need
   PTS values of <50ms, 250ms and >350ms respectively. Values in this range can all
   be constructed within the lowest 2 bytes of the PTS using the formula:
   (val_in_ms * 90 * 2) + 1 = apparent PTS value including first marker bit
*/

/* PES data stream containing simple text data - well synced - shouldn't cause problems */
static uint8_t f_simple_txt_data[] =
{
    0x00U, 0x00U, 0x11U, 0xa2U, 0xffU, 0x00U, 0x10U, 0x23U, /* random garbage before the real data */
    0x12U, 0x23U, 0x34U, 0x45U, 0x56U, 0x67U, 0x78U, 0x89U,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* multiple padding packets to allow syncing */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x01U,               /* MSCQ1167569 header for 1 byte padding packet */
    0xffU,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* header for 16 byte padding packet */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* header for 16 byte padding packet */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* header for 16 byte padding packet */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
     0x00U, 0x00U, 0x01U, 0xbdU, 0x00U, 0xb2U,               /* header for 178 byte private packet */
    0x85U, 0x80U,                                           /* control bits indicating PTS present - see ISO/IEC 13818-1 */
    0x24U,                                                  /* PES_header_data_length - 0x24 mandated by EN 301 775 */
    0x21U, 0x00U, 0x01U, 0xafU, 0xc9U,                      /* PTS inc marker bits = 250ms using above formula */
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, /* stuffing bytes to make up 0x24 header length */
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x10U,                                                  /* data identifier */
    0x03U, 0x2cU, 0xf5U, 0xe4U,                             /* data unit id and length, VBI line (21) + control bits, framing code (non-inv teletxt) */
    0x20U, 0x21U, 0x22U, 0x23U, 0x24U, 0x25U, 0x26U, 0x27U, /* 42 bytes of data - just incrementing numbers here */
    0x28U, 0x29U, 0x2aU, 0x2bU, 0x2cU, 0x2dU, 0x2eU, 0x2fU,
    0x30U, 0x31U, 0x32U, 0x33U, 0x34U, 0x35U, 0x36U, 0x37U,
    0x38U, 0x39U, 0x3aU, 0x3bU, 0x3cU, 0x3dU, 0x3eU, 0x3fU,
    0x40U, 0x41U, 0x42U, 0x43U, 0x44U, 0x45U, 0x46U, 0x47U,
    0x48U, 0x49U,
    0x03U, 0x2cU, 0xf6U, 0xe4U,                              /* data unit id and length, VBI line (22) + control bits, framing code (non-inv teletxt) */
    0x30U, 0x31U, 0x32U, 0x33U, 0x34U, 0x35U, 0x36U, 0x37U, /* 42 bytes of data - just incrementing numbers here */
    0x38U, 0x39U, 0x3aU, 0x3bU, 0x3cU, 0x3dU, 0x3eU, 0x3fU,
    0x40U, 0x41U, 0x42U, 0x43U, 0x44U, 0x45U, 0x46U, 0x47U,
    0x48U, 0x49U, 0x4aU, 0x4bU, 0x4cU, 0x4dU, 0x4eU, 0x4fU,
    0x50U, 0x51U, 0x52U, 0x53U, 0x54U, 0x55U, 0x56U, 0x57U,
    0x58U, 0x59U,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, /* stuffing bytes to make up 178 byte packet length */
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbdU, 0x00U, 0xb2U,               /* header for 178 byte private packet */
    0x85U, 0x80U,                                           /* control bits indicating PTS present - see ISO/IEC 13818-1 */
    0x24U,                                                  /* PES_header_data_length - 0x24 mandated by EN 301 775 */
    0x21U, 0x00U, 0x01U, 0xf9U, 0x9dU,                      /* PTS inc marker bits = 355ms using above formula */
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, /* stuffing bytes to make up 0x24 header length */
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x10U,                                                  /* data identifier */
    0x03U, 0x2cU, 0xf4U, 0xe4U,                             /* data unit id and length, VBI line (20) + control bits, framing code (non-inv teletxt) */
    0x40U, 0x41U, 0x42U, 0x43U, 0x44U, 0x45U, 0x46U, 0x47U, /* 42 bytes of data - just incrementing numbers here */
    0x48U, 0x49U, 0x4aU, 0x4bU, 0x4cU, 0x4dU, 0x4eU, 0x4fU,
    0x50U, 0x51U, 0x52U, 0x53U, 0x54U, 0x55U, 0x56U, 0x57U,
    0x58U, 0x59U, 0x5aU, 0x5bU, 0x5cU, 0x5dU, 0x5eU, 0x5fU,
    0x60U, 0x61U, 0x62U, 0x63U, 0x64U, 0x65U, 0x66U, 0x67U,
    0x68U, 0x69U,
    0x03U, 0x2cU, 0xf5U, 0xe4U,                             /* data unit id and length, VBI line (21) + control bits, framing code (non-inv teletxt) */
    0x50U, 0x51U, 0x52U, 0x53U, 0x54U, 0x55U, 0x56U, 0x57U, /* 42 bytes of data - just incrementing numbers here */
    0x58U, 0x59U, 0x5aU, 0x5bU, 0x5cU, 0x5dU, 0x5eU, 0x5fU,
    0x60U, 0x61U, 0x62U, 0x63U, 0x64U, 0x65U, 0x66U, 0x67U,
    0x68U, 0x69U, 0x6aU, 0x6bU, 0x6cU, 0x6dU, 0x6eU, 0x6fU,
    0x70U, 0x71U, 0x72U, 0x73U, 0x74U, 0x75U, 0x76U, 0x77U,
    0x78U, 0x79U,
    0x03U, 0x2cU, 0xf6U, 0xe4U,                             /* data unit id and length, VBI line (22) + control bits, framing code (non-inv teletxt) */
    0x60U, 0x61U, 0x62U, 0x63U, 0x64U, 0x65U, 0x66U, 0x67U, /* 42 bytes of data - just incrementing numbers here */
    0x68U, 0x69U, 0x6aU, 0x6bU, 0x6cU, 0x6dU, 0x6eU, 0x6fU,
    0x70U, 0x71U, 0x72U, 0x73U, 0x74U, 0x75U, 0x76U, 0x77U,
    0x78U, 0x79U, 0x7aU, 0x7bU, 0x7cU, 0x7dU, 0x7eU, 0x7fU,
    0x80U, 0x81U, 0x82U, 0x83U, 0x84U, 0x85U, 0x86U, 0x87U,
    0x88U, 0x89U,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* header for 16 byte padding packet */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU
};

/* PES data stream containing simple text data but with no PTS - should be handled ok */
static uint8_t f_no_pts_txt_data[] =
{
    0x00U, 0x00U, 0x11U, 0xa2U, 0xffU, 0x00U, 0x10U, 0x23U, /* random garbage before the real data */
    0x12U, 0x23U, 0x34U, 0x45U, 0x56U, 0x67U, 0x78U, 0x89U,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* multiple padding packets to allow syncing */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* header for 16 byte padding packet */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* header for 16 byte padding packet */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* header for 16 byte padding packet */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* header for 16 byte padding packet */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbdU, 0x00U, 0xb2U,               /* header for 178 byte private packet - mandated by EN 301 775 */
    0x85U, 0x00U,                                           /* control bits indicating no PTS present - see ISO/IEC 13818-1 */
    0x24U,                                                  /* PES_header_data_length - 0x24 mandated by EN 301 775 */
    0x21U, 0x00U, 0x01U, 0x00U, 0x01U,                      /* PTS - only marker bits set */
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, /* stuffing bytes to make up 0x24 header length */
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x10U,                                                  /* data identifier */
    0x03U, 0x2cU, 0xf5U, 0xe4U,                             /* data unit id and length, VBI line (21) + control bits, framing code (non-inv teletxt) */
    0x00U, 0x01U, 0x02U, 0x03U, 0x04U, 0x05U, 0x06U, 0x07U, /* 42 bytes of data - just incrementing numbers here */
    0x08U, 0x09U, 0x0aU, 0x0bU, 0x0cU, 0x0dU, 0x0eU, 0x0fU,
    0x10U, 0x11U, 0x12U, 0x13U, 0x14U, 0x15U, 0x16U, 0x17U,
    0x18U, 0x19U, 0x1aU, 0x1bU, 0x1cU, 0x1dU, 0x1eU, 0x1fU,
    0x20U, 0x21U, 0x22U, 0x23U, 0x24U, 0x25U, 0x26U, 0x27U,
    0x28U, 0x29U,
    0x03U, 0x2cU, 0xf6U, 0xe4U,                             /* data unit id and length, VBI line (22) + control bits, framing code (non-inv teletxt) */
    0x10U, 0x11U, 0x12U, 0x13U, 0x14U, 0x15U, 0x16U, 0x17U, /* 42 bytes of data - just incrementing numbers here */
    0x18U, 0x19U, 0x1aU, 0x1bU, 0x1cU, 0x1dU, 0x1eU, 0x1fU,
    0x20U, 0x21U, 0x22U, 0x23U, 0x24U, 0x25U, 0x26U, 0x27U,
    0x28U, 0x29U, 0x2aU, 0x2bU, 0x2cU, 0x2dU, 0x2eU, 0x2fU,
    0x30U, 0x31U, 0x32U, 0x33U, 0x34U, 0x35U, 0x36U, 0x37U,
    0x38U, 0x39U,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, /* stuffing bytes to make up 178 byte packet length */
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* header for 16 byte padding packet */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbdU, 0x00U, 0xb2U,               /* header for 178 byte private packet */
    0x85U, 0x00U,                                           /* control bits indicating no PTS present - see ISO/IEC 13818-1 */
    0x24U,                                                  /* PES_header_data_length - 0x24 mandated by EN 301 775 */
    0x21U, 0x00U, 0x01U, 0x00U, 0x01U,                      /* PTS - only marker bits set */
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, /* stuffing bytes to make up 0x24 header length */
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x10U,                                                  /* data identifier */
    0x03U, 0x2cU, 0xf5U, 0xe4U,                             /* data unit id and length, VBI line (21) + control bits, framing code (non-inv teletxt) */
    0x20U, 0x21U, 0x22U, 0x23U, 0x24U, 0x25U, 0x26U, 0x27U, /* 42 bytes of data - just incrementing numbers here */
    0x28U, 0x29U, 0x2aU, 0x2bU, 0x2cU, 0x2dU, 0x2eU, 0x2fU,
    0x30U, 0x31U, 0x32U, 0x33U, 0x34U, 0x35U, 0x36U, 0x37U,
    0x38U, 0x39U, 0x3aU, 0x3bU, 0x3cU, 0x3dU, 0x3eU, 0x3fU,
    0x40U, 0x41U, 0x42U, 0x43U, 0x44U, 0x45U, 0x46U, 0x47U,
    0x48U, 0x49U,
    0x03U, 0x2cU, 0xf6U, 0xe4U,                              /* data unit id and length, VBI line (22) + control bits, framing code (non-inv teletxt) */
    0x30U, 0x31U, 0x32U, 0x33U, 0x34U, 0x35U, 0x36U, 0x37U, /* 42 bytes of data - just incrementing numbers here */
    0x38U, 0x39U, 0x3aU, 0x3bU, 0x3cU, 0x3dU, 0x3eU, 0x3fU,
    0x40U, 0x41U, 0x42U, 0x43U, 0x44U, 0x45U, 0x46U, 0x47U,
    0x48U, 0x49U, 0x4aU, 0x4bU, 0x4cU, 0x4dU, 0x4eU, 0x4fU,
    0x50U, 0x51U, 0x52U, 0x53U, 0x54U, 0x55U, 0x56U, 0x57U,
    0x58U, 0x59U,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, /* stuffing bytes to make up 178 byte packet length */
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbdU, 0x00U, 0xb2U,               /* header for 178 byte private packet */
    0x85U, 0x00U,                                           /* control bits indicating no PTS present - see ISO/IEC 13818-1 */
    0x24U,                                                  /* PES_header_data_length - 0x24 mandated by EN 301 775 */
    0x21U, 0x00U, 0x01U, 0x00U, 0x01U,                      /* PTS - only marker bits set */
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, /* stuffing bytes to make up 0x24 header length */
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x10U,                                                  /* data identifier */
    0x03U, 0x2cU, 0xf4U, 0xe4U,                             /* data unit id and length, VBI line (20) + control bits, framing code (non-inv teletxt) */
    0x40U, 0x41U, 0x42U, 0x43U, 0x44U, 0x45U, 0x46U, 0x47U, /* 42 bytes of data - just incrementing numbers here */
    0x48U, 0x49U, 0x4aU, 0x4bU, 0x4cU, 0x4dU, 0x4eU, 0x4fU,
    0x50U, 0x51U, 0x52U, 0x53U, 0x54U, 0x55U, 0x56U, 0x57U,
    0x58U, 0x59U, 0x5aU, 0x5bU, 0x5cU, 0x5dU, 0x5eU, 0x5fU,
    0x60U, 0x61U, 0x62U, 0x63U, 0x64U, 0x65U, 0x66U, 0x67U,
    0x68U, 0x69U,
    0x03U, 0x2cU, 0xf5U, 0xe4U,                             /* data unit id and length, VBI line (21) + control bits, framing code (non-inv teletxt) */
    0x50U, 0x51U, 0x52U, 0x53U, 0x54U, 0x55U, 0x56U, 0x57U, /* 42 bytes of data - just incrementing numbers here */
    0x58U, 0x59U, 0x5aU, 0x5bU, 0x5cU, 0x5dU, 0x5eU, 0x5fU,
    0x60U, 0x61U, 0x62U, 0x63U, 0x64U, 0x65U, 0x66U, 0x67U,
    0x68U, 0x69U, 0x6aU, 0x6bU, 0x6cU, 0x6dU, 0x6eU, 0x6fU,
    0x70U, 0x71U, 0x72U, 0x73U, 0x74U, 0x75U, 0x76U, 0x77U,
    0x78U, 0x79U,
    0x03U, 0x2cU, 0xf6U, 0xe4U,                             /* data unit id and length, VBI line (22) + control bits, framing code (non-inv teletxt) */
    0x60U, 0x61U, 0x62U, 0x63U, 0x64U, 0x65U, 0x66U, 0x67U, /* 42 bytes of data - just incrementing numbers here */
    0x68U, 0x69U, 0x6aU, 0x6bU, 0x6cU, 0x6dU, 0x6eU, 0x6fU,
    0x70U, 0x71U, 0x72U, 0x73U, 0x74U, 0x75U, 0x76U, 0x77U,
    0x78U, 0x79U, 0x7aU, 0x7bU, 0x7cU, 0x7dU, 0x7eU, 0x7fU,
    0x80U, 0x81U, 0x82U, 0x83U, 0x84U, 0x85U, 0x86U, 0x87U,
    0x88U, 0x89U,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* header for 16 byte padding packet */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU
};

/* Lots of fake packet headers in a row - causes captrans_num_candidates to be exceeded. */
static uint8_t f_sync_problems[] =
{
    0x00U, 0x00U, 0x11U, 0xa2U, 0xffU, 0x00U, 0x10U, 0x23U, /* random garbage before the real data */
    0x12U, 0x23U, 0x34U, 0x45U, 0x56U, 0x67U, 0x78U, 0x89U,
    0x00U, 0x00U, 0x01U, 0xbdU, 0x02U, 0x00U, 0x81U, 0x11U, /* dummy #1 pointing 512 away */
    0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, /* candidate created and retained */
    0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U,
    0x00U, 0x00U, 0x01U, 0xbdU, 0xffU, 0xffU, 0x82U, 0x22U, /* dummy #2 pointing 64k away */
    0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, /* no candidate created */
    0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x20U, 0x83U, 0x33U, /* dummy #3 pointing 32 away */
    0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, /* candidate created but removed when #5 is processed */
    0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U,
    0x00U, 0x00U, 0x01U, 0xbdU, 0x02U, 0x01U, 0x84U, 0x44U, /* dummy #4 - pointing 513 away */
    0x44U, 0x44U, 0x44U, 0x44U, 0x44U, 0x44U, 0x44U, 0x44U, /* candidate created and retained */
    0x44U, 0x44U, 0x44U, 0x44U, 0x44U, 0x44U, 0x44U, 0x44U,
    0x00U, 0x00U, 0x01U, 0xbdU, 0x02U, 0x02U, 0x85U, 0x55U, /* dummy #5 - pointing 514 away */
    0x55U, 0x55U, 0x55U, 0x55U, 0x55U, 0x55U, 0x55U, 0x55U, /* candidate created and retained */
    0x55U, 0x55U, 0x55U, 0x55U, 0x55U, 0x55U, 0x55U, 0x55U,
    0x00U, 0x00U, 0x01U, 0xbdU, 0x02U, 0x03U, 0x86U, 0x66U, /* dummy #6 - pointing 515 away */
    0x66U, 0x66U, 0x66U, 0x66U, 0x66U, 0x66U, 0x66U, 0x66U, /* candidate created and retained */
    0x66U, 0x66U, 0x66U, 0x66U, 0x66U, 0x66U, 0x66U, 0x66U,
    0x00U, 0x00U, 0x01U, 0xbdU, 0x02U, 0x04U, 0x87U, 0x77U, /* dummy #7 - pointing 516 away */
    0x77U, 0x77U, 0x77U, 0x77U, 0x77U, 0x77U, 0x77U, 0x77U, /* candidate created and retained */
    0x77U, 0x77U, 0x77U, 0x77U, 0x77U, 0x77U, 0x77U, 0x77U,
    0x00U, 0x00U, 0x01U, 0xbdU, 0x02U, 0x05U, 0x88U, 0x88U, /* dummy #8 - pointing 517 away */
    0x88U, 0x88U, 0x88U, 0x88U, 0x88U, 0x88U, 0x88U, 0x88U, /* exceeds max num candidates - reset!! */
    0x88U, 0x88U, 0x88U, 0x88U, 0x88U, 0x88U, 0x88U, 0x88U,
    0x00U, 0x00U, 0x01U, 0xbdU, 0x02U, 0x06U, 0x89U, 0x99U, /* dummy #9 - pointing 518 away */
    0x99U, 0x99U, 0x99U, 0x99U, 0x99U, 0x99U, 0x99U, 0x99U, /* will probably be discarded during reset  */
    0x99U, 0x99U, 0x99U, 0x99U, 0x99U, 0x99U, 0x99U, 0x99U,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* multiple padding packets to allow syncing */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* header for 16 byte padding packet */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* header for 16 byte padding packet */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* header for 16 byte padding packet */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbdU, 0x00U, 0xb2U,               /* header for 178 byte private packet */
    0x85U, 0x80U,                                           /* control bits indicating PTS present - see ISO/IEC 13818-1 */
    0x24U,                                                  /* PES_header_data_length - 0x24 mandated by EN 301 775 */
    0x21U, 0x00U, 0x01U, 0xafU, 0xc9U,                      /* PTS inc marker bits = 250ms using above formula */
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, /* stuffing bytes to make up 0x24 header length */
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x10U,                                                  /* data identifier */
    0x03U, 0x2cU, 0xf4U, 0xe4U,                             /* data unit id and length, VBI line (20) + control bits, framing code (non-inv teletxt) */
    0x40U, 0x41U, 0x42U, 0x43U, 0x44U, 0x45U, 0x46U, 0x47U, /* 42 bytes of data - just incrementing numbers here */
    0x48U, 0x49U, 0x4aU, 0x4bU, 0x4cU, 0x4dU, 0x4eU, 0x4fU,
    0x50U, 0x51U, 0x52U, 0x53U, 0x54U, 0x55U, 0x56U, 0x57U,
    0x58U, 0x59U, 0x5aU, 0x5bU, 0x5cU, 0x5dU, 0x5eU, 0x5fU,
    0x60U, 0x61U, 0x62U, 0x63U, 0x64U, 0x65U, 0x66U, 0x67U,
    0x68U, 0x69U,
    0x03U, 0x2cU, 0xf5U, 0xe4U,                             /* data unit id and length, VBI line (21) + control bits, framing code (non-inv teletxt) */
    0x50U, 0x51U, 0x52U, 0x53U, 0x54U, 0x55U, 0x56U, 0x57U, /* 42 bytes of data - just incrementing numbers here */
    0x58U, 0x59U, 0x5aU, 0x5bU, 0x5cU, 0x5dU, 0x5eU, 0x5fU,
    0x60U, 0x61U, 0x62U, 0x63U, 0x64U, 0x65U, 0x66U, 0x67U,
    0x68U, 0x69U, 0x6aU, 0x6bU, 0x6cU, 0x6dU, 0x6eU, 0x6fU,
    0x70U, 0x71U, 0x72U, 0x73U, 0x74U, 0x75U, 0x76U, 0x77U,
    0x78U, 0x79U,
    0x03U, 0x2cU, 0xf6U, 0xe4U,                             /* data unit id and length, VBI line (22) + control bits, framing code (non-inv teletxt) */
    0x60U, 0x61U, 0x62U, 0x63U, 0x64U, 0x65U, 0x66U, 0x67U, /* 42 bytes of data - just incrementing numbers here */
    0x68U, 0x69U, 0x6aU, 0x6bU, 0x6cU, 0x6dU, 0x6eU, 0x6fU,
    0x70U, 0x71U, 0x72U, 0x73U, 0x74U, 0x75U, 0x76U, 0x77U,
    0x78U, 0x79U, 0x7aU, 0x7bU, 0x7cU, 0x7dU, 0x7eU, 0x7fU,
    0x80U, 0x81U, 0x82U, 0x83U, 0x84U, 0x85U, 0x86U, 0x87U,
    0x88U, 0x89U,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* header for 16 byte padding packet */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, /* invalid data where packet header is expected */
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, /* causes reset!! */
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
};

/* Lots of garbage data before packet headers start. Causes incoming buffer overflow if
   buffer size is set to 200 or so. After the reset it should succeed in syncing up however. */
static uint8_t f_buffer_overflow[] =
{
    0x00U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, /* random garbage before the real data */
    0x01U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U,
    0x00U, 0x00U, 0x01U, 0xbdU, 0x00U, 0xb2U, 0x85U, 0x11U, /* dummy header for 178 byte packet */
    0x00U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U,
    0x01U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U,
    0x02U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U,
    0x03U, 0x11U, 0x00U, 0x00U, 0x01U, 0xbdU, 0x11U, 0x11U, /* not a complete match for a BD or BE header - */
    0x04U, 0x11U, 0x00U, 0x00U, 0x01U, 0xbeU, 0x11U, 0x11U, /* maximises coverage in CAPTRANS_CheckIfPesIdBlock */
    0x05U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U,
    0x06U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U,
    0x07U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U,
    0x08U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U,
    0x09U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U,
    0x0aU, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U,
    0x0bU, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U,
    0x0cU, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U,
    0x0dU, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U,
    0x0eU, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U,
    0x0fU, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U,
    0x00U, 0x00U, 0x01U, 0xbdU, 0x00U, 0xb2U, 0x85U, 0x22U, /* dummy header for 178 byte packet */
    0x00U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U,
    0x01U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U,
    0x02U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U,
    0x03U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, /* Overflow occurs somewhere about here */
    0x04U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U,
    0x05U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U,
    0x06U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U,
    0x07U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U,
    0x08U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U,
    0x09U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U,
    0x0aU, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U,
    0x0bU, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U,
    0x0cU, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U,
    0x0dU, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U,
    0x0eU, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U,
    0x0fU, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U, 0x22U,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* multiple padding packets to allow syncing */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* header for 16 byte padding packet */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* header for 16 byte padding packet */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* header for 16 byte padding packet */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* header for 16 byte padding packet */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* header for 16 byte padding packet */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* header for 16 byte padding packet */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbeU, 0x00U, 0x10U,               /* header for 16 byte padding packet */
    0x8fU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU,
    0x00U, 0x00U, 0x01U, 0xbdU, 0x00U, 0x66U,               /* header for 102 byte private packet - mandated by EN 301 775 */
    0x85U, 0x80U,                                           /* control bits indicating PTS present - see ISO/IEC 13818-1 */
    0x24U,                                                  /* PES_header_data_length - 0x24 mandated by EN 301 775 */
    0x21U, 0x00U, 0x01U, 0xafU, 0xc9U,                      /* PTS inc marker bits = 250ms using above formula */
    0x00U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U,
    0x01U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U,
    0x02U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U,
    0x03U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U,
    0x04U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U,
    0x05U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U,
    0x06U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U,
    0x07U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U,
    0x08U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U,
    0x09U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U,
    0x0aU, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U,
    0x0bU, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0x33U, 0xffU
};


/* Empty packet data array - used when no packet data should be received */
static CAPTRANS_TEST_EXPECTED_PACKET_DATA f_no_packet_data[] =
{
    {CAPTRANS_INPUT_FLAG_NONE,              0U,    0U,     NULL}
};

/* The expected packet data when f_simple_txt_data is used with no problems */
static CAPTRANS_TEST_EXPECTED_PACKET_DATA f_expected_txt_packet_data_01[] =
{
    {CAPTRANS_INPUT_FLAG_DATA_COMPLETE,   139U,    22500U,     NULL},
    {CAPTRANS_INPUT_FLAG_DATA_COMPLETE,   139U,    31950U,     NULL},
    {CAPTRANS_INPUT_FLAG_NONE,              0U,    0U,         NULL}
};

/* The expected packet data when f_no_pts_txt_data is used */
static CAPTRANS_TEST_EXPECTED_PACKET_DATA f_expected_txt_packet_data_02[] =
{
    {CAPTRANS_INPUT_FLAG_DATA_COMPLETE,   139U,    0U,     NULL},
    {CAPTRANS_INPUT_FLAG_DATA_COMPLETE,   139U,    0U,     NULL},
    {CAPTRANS_INPUT_FLAG_DATA_COMPLETE,   139U,    0U,     NULL},
    {CAPTRANS_INPUT_FLAG_NONE,              0U,    0U,     NULL}
};

/* The expected packet data when f_simple_txt_data is used but with resets before and after */
static CAPTRANS_TEST_EXPECTED_PACKET_DATA f_expected_txt_packet_data_03[] =
{
    {CAPTRANS_INPUT_FLAG_RESET_OCCURRED,    0U,    0U,         NULL},
    {CAPTRANS_INPUT_FLAG_DATA_COMPLETE,   139U,    22500U,     NULL},
    {CAPTRANS_INPUT_FLAG_DATA_COMPLETE,   139U,    31950U,     NULL},
    {CAPTRANS_INPUT_FLAG_RESET_OCCURRED,    0U,    0U,         NULL},
    {CAPTRANS_INPUT_FLAG_NONE,              0U,    0U,         NULL}
};

/* The expected packet data when f_sync_problems is used */
static CAPTRANS_TEST_EXPECTED_PACKET_DATA f_expected_txt_packet_data_04[] =
{
    {CAPTRANS_INPUT_FLAG_RESET_OCCURRED,    0U,    0U,     NULL},
    {CAPTRANS_INPUT_FLAG_DATA_COMPLETE,   139U,    22500U, NULL},
    {CAPTRANS_INPUT_FLAG_RESET_OCCURRED,    0U,    0U,		NULL},
    {CAPTRANS_INPUT_FLAG_NONE,              0U,    0U,		NULL}
};

/* The expected packet data when f_simple_txt_data is used with a data discarded event */
static CAPTRANS_TEST_EXPECTED_PACKET_DATA f_expected_txt_packet_data_05[] =
{
    {CAPTRANS_INPUT_FLAG_DATA_COMPLETE,   139U,    22500U,     NULL},
    {CAPTRANS_INPUT_FLAG_DATA_COMPLETE,   139U,    31950U,     NULL},
    {CAPTRANS_INPUT_FLAG_RESET_OCCURRED,    0U,    0U,         NULL},
    {CAPTRANS_INPUT_FLAG_DATA_COMPLETE,   139U,    22500U,     NULL},
    {CAPTRANS_INPUT_FLAG_DATA_COMPLETE,   139U,    31950U,     NULL},
    {CAPTRANS_INPUT_FLAG_RESET_OCCURRED,    0U,    0U,         NULL},
    {CAPTRANS_INPUT_FLAG_DATA_COMPLETE,   139U,    22500U,     NULL},
    {CAPTRANS_INPUT_FLAG_DATA_COMPLETE,   139U,    31950U,     NULL},
    {CAPTRANS_INPUT_FLAG_NONE,              0U,    0U,         NULL}
};

/* The expected packet data when f_buffer_overflow is used */
static CAPTRANS_TEST_EXPECTED_PACKET_DATA f_expected_txt_packet_data_06[] =
{
    {CAPTRANS_INPUT_FLAG_RESET_OCCURRED,    0U,    0U,         NULL},  /* Buffer overflow */
    {CAPTRANS_INPUT_FLAG_DATA_COMPLETE,    63U,    22500U,     NULL},
    {CAPTRANS_INPUT_FLAG_NONE,              0U,    0U,         NULL}
};

/* Just check the CC data is passed through unmodified - so have an Emily Dickenson poem :) */
static char f_closed_caption_data_1[] =	"Because I could not stop for Death,"
                                        "He kindly stopped for me;"
                                        "The carriage held but just ourselves"
                                        "And Immortality."
                                        "We slowly drove, he knew no haste,"
                                        "And I had put away"
                                        "My labor, and my leisure too,"
                                        "For his civility."
                                        "We passed the school, where children strove"
                                        "At recess, in the ring;"
                                        "We passed the fields of gazing grain,"
                                        "We passed the setting sun."
                                        "Or rather, he passed us;"
                                        "The dews grew quivering and chill,"
                                        "For only gossamer my gown,"
                                        "My tippet only tulle."
                                        "We paused before a house that seemed"
                                        "A swelling of the ground;"
                                        "The roof was scarcely visible,"
                                        "The cornice but a mound."
                                        "Since then 'tis centuries, and yet each"
                                        "Feels shorter than the day"
                                        "I first surmised the horses' heads"
                                        "Were toward eternity.";

/* And some Pam Ayres too */
static char f_closed_caption_data_2[] =	"Don't lay me in some gloomy churchyard shaded by a wall"
                                        "Where the dust of ancient bones has spread a dryness over all,"
                                        "Lay me in some leafy loam where, sheltered from the cold"
                                        "Little seeds investigate and tender leaves unfold."
                                        "There kindly and affectionately, plant a native tree"
                                        "To grow resplendent before God and hold some part of me."
                                        "The roots will not disturb me as they wend their peaceful way"
                                        "To build the fine and bountiful, from closure and decay."
                                        "To seek their small requirements so that when their work is done"
                                        "I'll be tall and standing strongly in the beauty of the sun.";

/* The expected packet data when closed captions is used */
static CAPTRANS_TEST_EXPECTED_PACKET_DATA f_expected_closed_caption_data[] =
{
    {CAPTRANS_INPUT_FLAG_DATA_COMPLETE,    680U,    22500U,     (uint8_t *)f_closed_caption_data_1},  /* Discarded */
    {CAPTRANS_INPUT_FLAG_DATA_COMPLETE,    573U,    31950U,     (uint8_t *)f_closed_caption_data_2},
    {CAPTRANS_INPUT_FLAG_NONE,              0U,    0U,         NULL}
};

/*****************************************************************************/
/**                                                                         **/
/**                          Function Prototypes                            **/
/**                                                                         **/
/*****************************************************************************/

static void CAPTRANS_TEST_ClientCallbackFunction(CAPTRANS_DECODER_Handle decode,
                                                        ClockValue pts,
                                                        const uint8_t* data,
                                                        uint32_t data_length,
                                                        CAPTRANS_INPUT_FLAGS aux_data);

static void CAPTRANS_TEST_LowThresholdCallbackFunction(MPM_ESDECODE_STREAM_HANDLE stream_handle);

static void CAPTRANS_TEST_ResetReceivedData(void);

static void CAPTRANS_TEST_CheckReceivedPacketData(const CAPTRANS_TEST_EXPECTED_PACKET_DATA *expected_data);

static void CAPTRANS_TEST_PerformSimpleJobSequence(bool delivery_enabled,
                                                  MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                  uint32_t test_control,
                                                  uint32_t stream_type,
                                                  uint32_t pes_data_len,
                                                  uint8_t *pes_data,
                                                  bool discard_mode);

static void CAPTRANS_TEST_WriteSubFileData(const uint8_t * data, const uint32_t length, MPM_ESDECODE_STREAM_HANDLE stream);

static void CAPTRANS_INPUT_TESTsimpleTextJobDeliverOn(void);

static void CAPTRANS_INPUT_TESTsimpleTextJobDeliverOff(void);

//static void CAPTRANS_INPUT_TESTsimpleSubsJobDeliverOn(void);

static void CAPTRANS_INPUT_TESTnoPtsTextJobDeliverOn(void);

static void CAPTRANS_INPUT_TESTmultipleSyncProblems(void);

static void CAPTRANS_INPUT_TESTsmallBufTextJob_Wrap(void);

static void CAPTRANS_INPUT_TESTsmallBufTextJob_WrapMemmove(void);

static void CAPTRANS_INPUT_TESTinduceBufferOverflow(void);

static void CAPTRANS_INPUT_TESTforceDeliverReset(void);

static void CAPTRANS_INPUT_TESTforceDataDiscarded(void);

static void CAPTRANS_INPUT_TESTskipDataConsumed(void);

static void CAPTRANS_INPUT_TESThandleBadClosureSequence(void);

static void CAPTRANS_INPUT_TESToutOfSequenceCalls(void);

static void CAPTRANS_INPUT_TESTlockProblems(void);

static void CAPTRANS_INPUT_TESTsimpleSubsFileJobDeliverOn(void);

static void CAPTRANS_INPUT_TESTsmallBufFileJob_Wrap(void);

static void CAPTRANS_INPUT_TESTsetDiscardMode(void);

static void CAPTRANS_INPUT_TESTFileJobExtendedTesting(void);

/*****************************************************************************/
/**                                                                         **/
/**                         Test Helper Functions                           **/
/**                                                                         **/
/*****************************************************************************/
static void CAPTRANS_TEST_ClientCallbackFunction(CAPTRANS_DECODER_Handle decode,
                                                        ClockValue pts,
                                                        const uint8_t* data,
                                                        uint32_t data_length,
                                                        CAPTRANS_INPUT_FLAGS aux_data)
{
    uint32_t pts_low = pts.low;
    bool valid_callback = false;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_ConfigPesFilter");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("CAPTRANS_TEST_ClientCallbackFunction - Received packet data_length %d pts_low %d aux_data %d",
                                         data_length, pts_low, aux_data));

    if (f_num_valid_packets_client < CAPTRANS_TEST_MAX_NUM_PACKETS)
    {
        switch (aux_data)
        {
            case CAPTRANS_INPUT_FLAG_RESET_OCCURRED:
                valid_callback = true;
                data_length = 0U;
                pts_low = 0U;
                break;

            case CAPTRANS_INPUT_FLAG_DATA_COMPLETE:
                valid_callback = true;
                break;

            case CAPTRANS_INPUT_FLAG_NONE:
            default:
                valid_callback = false;
                break;
        }
    }

    if (valid_callback == true)
    {
        /* Save packet data */
        f_received_packet_data[f_num_valid_packets_client].aux_data = aux_data;
        f_received_packet_data[f_num_valid_packets_client].data_length = data_length;
        f_received_packet_data[f_num_valid_packets_client].pts_low = pts_low;
        DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("CAPTRANS_TEST_ClientCallbackFunction - f_num_valid_packets_client %d",f_num_valid_packets_client));

        if(data_length != 0U)
        {
            f_received_packet_data[f_num_valid_packets_client].data = MEMMAN_API_AllocStaticP(p_captrans_test_mem_pool_handle, data_length);
            memset(f_received_packet_data[f_num_valid_packets_client].data, 0, (size_t)data_length);
            if (NULL != f_received_packet_data[f_num_valid_packets_client].data)
            {
                (void)memcpy(f_received_packet_data[f_num_valid_packets_client].data, data, (size_t)data_length);
            }
            else
            {
                CAPTRANS_TEST_CU_FAIL("Failed to allocate memory for data");
            }
        }

        f_num_valid_packets_client++;
    }
    else
    {
        f_num_invalid_packets_client++;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}


static void CAPTRANS_TEST_LowThresholdCallbackFunction(MPM_ESDECODE_STREAM_HANDLE stream_handle)
{
    int rv;
    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_LowThresholdCallbackFunction");

    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(stream_handle, f_stream_handle);
    f_num_callbacks++;
    DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Callback called - num_callbacks %u", f_num_callbacks));
    rv = sem_post(&f_test_sem);
    CAPTRANS_TEST_CU_ASSERT_NOT_EQUAL_INT(-1, rv);
}

static void CAPTRANS_TEST_ResetReceivedData(void)
{
    uint32_t i;

    f_num_valid_packets_client = 0U;
    f_num_invalid_packets_client = 0U;

    for (i = 0U; i < CAPTRANS_TEST_MAX_NUM_PACKETS; i++)
    {
        f_received_packet_data[i].aux_data      = 0U;
        f_received_packet_data[i].data_length   = 0U;
        f_received_packet_data[i].pts_low       = 0U;

        if (NULL != f_received_packet_data[i].data)
        {
            (void)MEMMAN_API_FreeStaticP(p_captrans_test_mem_pool_handle, f_received_packet_data[i].data);
            f_received_packet_data[i].data = NULL;
        }
    }
}

static void CAPTRANS_TEST_CheckReceivedPacketData(const CAPTRANS_TEST_EXPECTED_PACKET_DATA *expected_data)
{
    uint32_t i = 0U;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_CheckReceivedPacketData");

    CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(f_num_invalid_packets_client, 0U);

    /* Check that all the expected data has been received */
    while (expected_data[i].aux_data != CAPTRANS_INPUT_FLAG_NONE)
    {
        /* Check received data vs. expected */
        CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(f_received_packet_data[i].aux_data,      expected_data[i].aux_data);
        CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(f_received_packet_data[i].data_length, expected_data[i].data_length);
        CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(f_received_packet_data[i].pts_low,       expected_data[i].pts_low);

        if ((f_received_packet_data[i].aux_data != expected_data[i].aux_data) ||
            (f_received_packet_data[i].data_length != expected_data[i].data_length) ||
            (f_received_packet_data[i].pts_low != expected_data[i].pts_low))
        {
            DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Packet #%d aux_data %d expected %d", i, f_received_packet_data[i].aux_data, expected_data[i].aux_data));
            DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Packet #%d length %d expected %d", i, f_received_packet_data[i].data_length, expected_data[i].data_length));
            DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Packet #%d pts_low %d expected %d", i, f_received_packet_data[i].pts_low, expected_data[i].pts_low));
        }

        /* Also check data content if specified */
        if (expected_data[i].data != NULL)
        {
            if (memcmp(f_received_packet_data[i].data, expected_data[i].data, (size_t)f_received_packet_data[i].data_length) != 0)
            {
                char l_present[51] = {'\0'};
                char l_expected[51] = {'\0'};

                (void)snprintf(l_present, sizeof(l_present) - 1U, (char *)f_received_packet_data[i].data);
                (void)snprintf(l_expected, sizeof(l_expected) - 1U, (char *)expected_data[i].data);

                DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Expected:- %s\n\n", l_expected));
                DIAG_LOG_INFO(CAPTRANS_TEST_LogID, ("Present:- %s\n\n", l_present));

                CAPTRANS_TEST_CU_FAIL("Differences in received packet data");
            }
        }

        i++;
    }

    /* And that we haven't received any extra data */
    if (i < CAPTRANS_TEST_MAX_NUM_PACKETS)
    {
        CAPTRANS_TEST_CU_ASSERT_EQUAL_UINT(f_received_packet_data[i].data_length, 0U);
    }
}

static void CAPTRANS_TEST_PerformSimpleJobSequence(bool delivery_enabled,
                                                  MPM_ESDECODE_STREAM_HANDLE stream_handle,
                                                  uint32_t test_control,
                                                  uint32_t stream_type,
                                                  uint32_t pes_data_len,
                                                  uint8_t *pes_data,
                                                  bool discard_mode)
{
    SYSTEM_STATUS status;
    MCM_MEDIACONN_HANDLE mediaconn_handle = 0x11U;
    CAPTRANS_INPUT_REQUEST_HANDLE request_handle = CAPTRANS_INPUT_REQUEST_HANDLE_INVALID;
    MPM_ESDECODE_DATA_SOURCE data_source;

    DIAG_DECLARE_FUNCTION("CAPTRANS_TEST_PerformSimpleJobSequence");

    status = CAPTRANS_INPUT_Init();
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    status = CAPTRANS_INPUT_EsDecode_Init();
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    CAPTRANS_INPUT_TESTRegisterEsDecoders();

    data_source.data_type = stream_type;
    data_source.data_system_object = SYSTEMOBJECT_HANDLE_INVALID;
    if (stream_type == SVM_CAPTRANS_ESDECODE_DATA_TYPE_SUBTITLE_FILE)
    {
        data_source.data_locator.sub_locator.pfn_threshold_crossed = CAPTRANS_TEST_LowThresholdCallbackFunction;
    }
    else
    {
        char path[] = "/dev/nds/demux0/elementaryfilter";

        data_source.data_locator.pes_locator.tpid_filter_id = 0U;
        memcpy(data_source.data_locator.pes_locator.es_filter_path, path, sizeof(path));
    }

    /* Reset the static variables for packet data */
    CAPTRANS_TEST_ResetReceivedData();

    /* Send the PES data to the test server */
    status = CAPTRANS_TEST_LoadPesData(pes_data_len, pes_data, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_OpenDecoder(stream_handle, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    /* Decoder must be configured before delivery is enabled!! */
    status = CAPTRANS_TEST_ConfigDecoder(mediaconn_handle,
                                               stream_handle,
                                               data_source,
                                               MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    if (delivery_enabled == true)
    {
        status = CAPTRANS_INPUT_EnableCaptionDelivery(stream_handle,
                                                        CAPTRANS_TEST_ClientCallbackFunction,
                                                        f_client_handle,
                                                        &request_handle);
        CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);
    }

    status = CAPTRANS_TEST_StartFiltering(stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_StartDecoding(stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    /* Allow the device monitor thread to run */
    (void)usleep(1000U);

#if 0
    if (stream_type == SVM_CAPTRANS_ESDECODE_DATA_TYPE_SUBTITLE_FILE)
    {
        //status = CAPTRANS_TEST_SetSubDiscardMode(stream_handle, discard_mode);

        CAPTRANS_TEST_WriteSubFileData(pes_data, pes_data_len, stream_handle);
    }
    else
    {
    #endif
     {
        /* This causes CAPTRANS_TEST to generate simulated CDI events
    indicating that data is available. It then supplies known dummy data
    to the CAPTRANS server component. */
        status = CAPTRANS_TEST_PlayDataStream(stream_handle, test_control);
        CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    }

    /* Allow all the display alarms to be handled */
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);

    if (delivery_enabled == true)
    {
        status = CAPTRANS_INPUT_DisableCaptionDelivery(request_handle);
        CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);
    }

    status = CAPTRANS_TEST_StopDecoding(stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_StopFiltering(stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    status = CAPTRANS_TEST_CloseDecoder(stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);

    CAPTRANS_INPUT_TESTUnRegisterEsDecoders();

    status = CAPTRANS_INPUT_EsDecode_Term();
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    //status = CAPTRANS_INPUT_Term();
    //CAPTRANS_TEST_CU_ASSERT_STATUS(status, MPM_ESDECODE_STATUS_OK);
}

/*****************************************************************************/
/**                                                                         **/
/**                              Real Test Cases                            **/
/**                                                                         **/
/*****************************************************************************/



/** @brief CAPTRANS_INPUT_TESTsimpleSubsJobDeliverOn
  * Configures and runs CAPTRANS for a DVB subtitle job that can be delivered.
  */
 void CAPTRANS_INPUT_TESTsimpleSubsJobDeliverOn(void)
{
    DIAG_DECLARE_FUNCTION("TEST_simpleSubsJobDeliverOn");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

CAPTRANS_CONTROL_Init();
    /* Stream type - DVB subtitles. Delivery - enabled. Pes data - f_simple_txt_data */
    CAPTRANS_TEST_PerformSimpleJobSequence(true,
                                          f_stream_handle,
                                          CAPTRANS_TEST_CONTROL_NONE,
                                          SVM_CAPTRANS_ESDECODE_DATA_TYPE_DVB_SUBTITLES,
                                          sizeof(f_simple_txt_data),
                                          f_simple_txt_data,
                                          false);

    /* Wait until all packet data should have been received */
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);
    CAPTRANS_TEST_CheckReceivedPacketData(f_expected_txt_packet_data_01);

    f_stream_handle++;

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}

/** @brief CAPTRANS_INPUT_TESTinduceBufferOverflow
  * Configures and runs CAPTRANS for a subtitle job that can be delivered.
  * Because the data has a large number of invalid bytes at the beginning
  * which are not discarded, the incoming buffer eventually overflows and
  * a reset occurs.
  *
  *
  *  @if REQPRO
  *  \li \b TEST 2.4
  *  \li \b REQUIREMENTS 461989 461990 193066 188858
  *  @endif
  *
  */
static void CAPTRANS_INPUT_TESTinduceBufferOverflow(void)
{
    uint32_t new_incoming_sub_size = 250U;
    uint32_t new_incoming_sub_res  = 50U;

    DIAG_DECLARE_FUNCTION("TEST_induceBufferOverflow");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    /* Just overide the incoming buffer for subtitle jobs - leave everything else untouched */
    CAPTRANS_TEST_OverrideConfigData(0U, 0U,
                                                    new_incoming_sub_size,
                                                    new_incoming_sub_res,
                                                    0U, 0U, 0U);

    /* Stream type - DVB subs. Delivery - enabled. Pes data - f_buffer_overflow */
    CAPTRANS_TEST_PerformSimpleJobSequence(true,
                                          f_stream_handle,
                                          CAPTRANS_TEST_CONTROL_NONE,
                                          SVM_CAPTRANS_ESDECODE_DATA_TYPE_DVB_SUBTITLES,
                                          sizeof(f_buffer_overflow),
                                          f_buffer_overflow,
                                          false);

    /* Wait until all packet data should have been received */
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);
    CAPTRANS_TEST_CheckReceivedPacketData(f_expected_txt_packet_data_06);

    CAPTRANS_TEST_RestoreConfigData();

    f_stream_handle++;

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}


/** @brief CAPTRANS_INPUT_TESThandleBadClosureSequence
  * Set up a standard text + delivery job but then close it
  * before disabling text or delivery.
  *
  */
static void CAPTRANS_INPUT_TESThandleBadClosureSequence(void)
{
    SYSTEM_STATUS status;
    MCM_MEDIACONN_HANDLE mediaconn_handle = 0x13U;
    CAPTRANS_INPUT_REQUEST_HANDLE request_handle = CAPTRANS_INPUT_REQUEST_HANDLE_INVALID;
    MPM_ESDECODE_DATA_SOURCE data_source;
    char path[] = "/dev/nds/demux0/elementaryfilter";

    DIAG_DECLARE_FUNCTION("TEST_handleBadClosureSequence");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    status = CAPTRANS_INPUT_Init();
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    status = CAPTRANS_INPUT_EsDecode_Init();
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    CAPTRANS_INPUT_TESTRegisterEsDecoders();

    data_source.data_type = SVM_CAPTRANS_ESDECODE_DATA_TYPE_DVB_SUBTITLES;
    data_source.data_system_object = SYSTEMOBJECT_HANDLE_INVALID;
    data_source.data_locator.pes_locator.tpid_filter_id = 0U;
    memcpy(data_source.data_locator.pes_locator.es_filter_path, path, sizeof(path));

    /* Reset the static variables for packet data */
    CAPTRANS_TEST_ResetReceivedData();

    /* Send the PES data to the test server */
    status = CAPTRANS_TEST_LoadPesData(sizeof(f_simple_txt_data), f_simple_txt_data, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_TEST_OpenDecoder(f_stream_handle, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Decoder must be configured before delivery is enabled!! */
    status = CAPTRANS_TEST_ConfigDecoder(mediaconn_handle,
                                               f_stream_handle,
                                               data_source,
                                               MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_INPUT_EnableCaptionDelivery(f_stream_handle,
                                                   CAPTRANS_TEST_ClientCallbackFunction,
                                                   f_client_handle,
                                                   &request_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_TEST_StartFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_TEST_StartDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Allow the device monitor thread to run */
    (void)usleep(1000U);

    status = CAPTRANS_TEST_PlayDataStream(f_stream_handle, CAPTRANS_TEST_CONTROL_NONE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_TEST_StopDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_TEST_StopFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Close decoder without stopping delivery first. Should be handled automatically */
    status = CAPTRANS_TEST_CloseDecoder(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Just returns ok if handle is not recognised */
    status = CAPTRANS_INPUT_DisableCaptionDelivery((request_handle));
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Wait until all packet data should have been received */
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);
    CAPTRANS_TEST_CheckReceivedPacketData(f_expected_txt_packet_data_01);

    CAPTRANS_INPUT_TESTUnRegisterEsDecoders();

    status = CAPTRANS_INPUT_EsDecode_Term();
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    status = CAPTRANS_INPUT_Term();
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    f_stream_handle++;
    f_client_handle++;

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}


/** @brief CAPTRANS_INPUT_TESToutOfSequenceCalls
  * Sets up a standard text job but makes a large number of out of
  * sequence calls along the way.
  *
  *
  *  @if REQPRO
  *  \li \b TEST 3.1
  *  \li \b REQUIREMENTS 461989 461990 461991 193066 193073
  *  @endif
  *
  */
static void CAPTRANS_INPUT_TESToutOfSequenceCalls(void)
{
    SYSTEM_STATUS status;
    uint32_t ret;
    MCM_MEDIACONN_HANDLE mediaconn_handle = 0x14U;
    CAPTRANS_INPUT_REQUEST_HANDLE request_handle = CAPTRANS_INPUT_REQUEST_HANDLE_INVALID;
    CAPTRANS_INPUT_REQUEST_HANDLE request_handle2;
    MPM_ESDECODE_DATA_SOURCE data_source;
    char path[] = "/dev/nds/demux0/elementaryfilter";
    uint32_t dummy;
    uint8_t dummy_data[] = {0xA5U, 0xA5U, 0xA5U, 0xA5U, 0xA5U};
    PTS dummy_pts = {0U, 0U};

    DIAG_DECLARE_FUNCTION("TEST_outOfSequenceCalls");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    status = CAPTRANS_INPUT_Init();
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    status = CAPTRANS_INPUT_EsDecode_Init();
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    CAPTRANS_INPUT_TESTRegisterEsDecoders();

    data_source.data_type = SVM_CAPTRANS_ESDECODE_DATA_TYPE_DVB_SUBTITLES;
    data_source.data_system_object = SYSTEMOBJECT_HANDLE_INVALID;
    data_source.data_locator.pes_locator.tpid_filter_id = 0U;
    memcpy(data_source.data_locator.pes_locator.es_filter_path, path, sizeof(path));

    /* Reset the static variables for packet data */
    CAPTRANS_TEST_ResetReceivedData();

    /* Send the PES data to the test server */
    status = CAPTRANS_TEST_LoadPesData(sizeof(f_simple_txt_data), f_simple_txt_data, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Decoder hasn't been opened or configured yet so this should fail */
    status = CAPTRANS_INPUT_EnableCaptionDelivery(f_stream_handle,
                                                   CAPTRANS_TEST_ClientCallbackFunction,
                                                   f_client_handle,
                                                   &request_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_PARAMETER_ERROR);

    /* Handle not yet recognised for config, start, stop, close sequence */
    status = CAPTRANS_TEST_ConfigDecoder(mediaconn_handle,
                                               f_stream_handle,
                                               data_source,
                                               MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_TEST_StartFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_TEST_StartDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_TEST_StopDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_TEST_StopFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_TEST_FlushBuffer(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_PARAMETER_ERROR);

    status = CAPTRANS_TEST_CloseDecoder(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_PARAMETER_ERROR);

    /* Open the decoder with invalid stream handle */
    status = CAPTRANS_TEST_OpenDecoder(SVM_CAPTRANS_ESDECODE_STREAM_HANDLE_INVALID, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_PARAMETER_ERROR);

    /* Open the decoder properly */
    status = CAPTRANS_TEST_OpenDecoder(f_stream_handle, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Open it again - should fail */
    status = CAPTRANS_TEST_OpenDecoder(f_stream_handle, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_PARAMETER_ERROR);

    /* Wrong state for following start, stop sequence */
    status = CAPTRANS_TEST_StartFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    status = CAPTRANS_TEST_StartDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    status = CAPTRANS_TEST_StopDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    status = CAPTRANS_TEST_StopFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    status = CAPTRANS_TEST_FlushBuffer(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    /* But close is valid from OPENED */
    status = CAPTRANS_TEST_CloseDecoder(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Check that we can't close the same one again */
    status = CAPTRANS_TEST_CloseDecoder(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_PARAMETER_ERROR);

    /* Now re-open the decoder and kick off the next phase */
    status = CAPTRANS_TEST_OpenDecoder(f_stream_handle, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Try to configure for an invalid caption type */
    data_source.data_type = SVM_CAPTRANS_ESDECODE_DATA_TYPE_NONE;
    status = CAPTRANS_TEST_ConfigDecoder(mediaconn_handle,
                                               f_stream_handle,
                                               data_source,
                                               MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    /* Now do the configure and enable delivery */
    data_source.data_type = SVM_CAPTRANS_ESDECODE_DATA_TYPE_DVB_SUBTITLES;
    status = CAPTRANS_TEST_ConfigDecoder(mediaconn_handle,
                                               f_stream_handle,
                                               data_source,
                                               MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Now try to configure the same decoder again */
    status = CAPTRANS_TEST_ConfigDecoder(mediaconn_handle,
                                               f_stream_handle,
                                               data_source,
                                               MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    status = CAPTRANS_INPUT_EnableCaptionDelivery(f_stream_handle,
                                                   CAPTRANS_TEST_ClientCallbackFunction,
                                                   f_client_handle,
                                                   &request_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Enable it again but with a different cookie - it should work I think */
    status = CAPTRANS_INPUT_EnableCaptionDelivery(f_stream_handle,
                                                   CAPTRANS_TEST_ClientCallbackFunction,
                                                   f_client_handle + 1U,
                                                   &request_handle2);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Could maybe be more adventurous with this later on but just close for now */
    status = CAPTRANS_INPUT_DisableCaptionDelivery(request_handle2);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_TEST_StartFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_TEST_StartDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Wrong state for configure */
    status = CAPTRANS_TEST_ConfigDecoder(mediaconn_handle,
                                               f_stream_handle,
                                               data_source,
                                               MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    /* Wrong state for close too! */
    status = CAPTRANS_TEST_CloseDecoder(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    /* Allow the device monitor thread to run */
    (void)usleep(1000U);

    status = CAPTRANS_TEST_PlayDataStream(f_stream_handle, CAPTRANS_TEST_CONTROL_NONE);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Allow all the display alarms to be handled */
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);

    /* Unrecognised handles */
    status = CAPTRANS_INPUT_ResetDataTransfer((request_handle + 1U));
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_PARAMETER_ERROR);

    /* Because CAPTRANS now automatically disables delivery when closing,
       it no longer returns an error if the handle is not recognised. */
    status = CAPTRANS_INPUT_DisableCaptionDelivery((request_handle + 1U));
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Now stop it properly */
    status = CAPTRANS_INPUT_DisableCaptionDelivery(request_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Try disabling again for good measure */
    status = CAPTRANS_INPUT_DisableCaptionDelivery(request_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_TEST_StopDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_TEST_StopFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_TEST_FlushBuffer(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_TEST_CloseDecoder(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Packet data should still be ok despite this messing around */
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);
    CAPTRANS_TEST_CheckReceivedPacketData(f_expected_txt_packet_data_01);

    CAPTRANS_INPUT_TESTUnRegisterEsDecoders();

    status = CAPTRANS_INPUT_EsDecode_Term();
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    status = CAPTRANS_INPUT_Term();
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    f_stream_handle++;
    f_client_handle++;

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}


/** @brief CAPTRANS_INPUT_TESTlockProblems
  * Tests that prevent CAPTRANS from being able to lock jobs when it expects to
  * be able to.
  *
  *
  *  @if REQPRO
  *  \li \b TEST 3.2
  *  \li \b REQUIREMENTS 461989 461990 461991 193066 193073
  *  @endif
  *
  */
static void CAPTRANS_INPUT_TESTlockProblems(void)
{
    SYSTEM_STATUS status;
    uint32_t ret;
    MCM_MEDIACONN_HANDLE mediaconn_handle = 0x15U;
    CAPTRANS_INPUT_REQUEST_HANDLE request_handle = CAPTRANS_INPUT_REQUEST_HANDLE_INVALID;
    MPM_ESDECODE_DATA_SOURCE data_source;
    char path[] = "/dev/nds/demux0/elementaryfilter";
    uint32_t dummy;
    uint8_t dummy_data[] = {0xA5U, 0xA5U, 0xA5U, 0xA5U, 0xA5U};
    PTS dummy_pts = {0U, 0U};

    DIAG_DECLARE_FUNCTION("TEST_lockProblems");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    status = CAPTRANS_INPUT_Init();
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    status = CAPTRANS_INPUT_EsDecode_Init();
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    CAPTRANS_INPUT_TESTRegisterEsDecoders();

    data_source.data_type = SVM_CAPTRANS_ESDECODE_DATA_TYPE_DVB_SUBTITLES;
    data_source.data_locator.pes_locator.tpid_filter_id = 0U;
    data_source.data_system_object = SYSTEMOBJECT_HANDLE_INVALID;
    memcpy(data_source.data_locator.pes_locator.es_filter_path, path, sizeof(path));

    /* Reset the static variables for packet data */
    CAPTRANS_TEST_ResetReceivedData();

    /* Send the PES data to the test server */
    status = CAPTRANS_TEST_LoadPesData(sizeof(f_simple_txt_data), f_simple_txt_data, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Grab the job list semaphore using this crudely hijacked function */
    CAPTRANS_TEST_OverrideConfigData(0U, 0U, 0U, 0U, CAPTRANS_TEST_LOCK_JOB_SEMAPHORE, 0U, 0U);

    /* Go through all the control operations - they should all fail */
    status = CAPTRANS_TEST_OpenDecoder(f_stream_handle, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    /* Now do the configure and enable delivery */
    status = CAPTRANS_TEST_ConfigDecoder(mediaconn_handle,
                                               f_stream_handle,
                                               data_source,
                                               MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    status = CAPTRANS_TEST_StartFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    status = CAPTRANS_TEST_StartDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    status = CAPTRANS_TEST_StopDecoding(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    status = CAPTRANS_TEST_StopFiltering(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    status = CAPTRANS_TEST_CloseDecoder(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    status = CAPTRANS_TEST_FlushBuffer(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    /* Now release the semaphore */
    CAPTRANS_TEST_RestoreConfigData();

    /* Now get a valid session going so that we can scupper the deliver interface calls too */
    status = CAPTRANS_TEST_OpenDecoder(f_stream_handle, true);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_TEST_ConfigDecoder(mediaconn_handle,
                                               f_stream_handle,
                                               data_source,
                                               MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Again, grab the job list semaphore */
    CAPTRANS_TEST_OverrideConfigData(0U, 0U, 0U, 0U, CAPTRANS_TEST_LOCK_JOB_SEMAPHORE, 0U, 0U);

    /* Get EnableCaptionDelivery to fail first */
    status = CAPTRANS_INPUT_EnableCaptionDelivery(f_stream_handle,
                                                   CAPTRANS_TEST_ClientCallbackFunction,
                                                   f_client_handle,
                                                   &request_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    /* Now release the semaphore so that we can really start delivery */
    CAPTRANS_TEST_RestoreConfigData();

    status = CAPTRANS_INPUT_EnableCaptionDelivery(f_stream_handle,
                                                   CAPTRANS_TEST_ClientCallbackFunction,
                                                   f_client_handle,
                                                   &request_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    /* Again, grab the semaphore so that we can get the other deliver functions to fail */
    CAPTRANS_TEST_OverrideConfigData(0U, 0U, 0U, 0U, CAPTRANS_TEST_LOCK_JOB_SEMAPHORE, 0U, 0U);

    status = CAPTRANS_INPUT_ResetDataTransfer((request_handle));
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    status = CAPTRANS_INPUT_DisableCaptionDelivery((request_handle));
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_NOT_OK);

    /* Now release the semaphore so that we can really disable delivery  */
    CAPTRANS_TEST_RestoreConfigData();

    status = CAPTRANS_INPUT_DisableCaptionDelivery((request_handle));
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    status = CAPTRANS_TEST_CloseDecoder(f_stream_handle);
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    CAPTRANS_INPUT_TESTUnRegisterEsDecoders();

    status = CAPTRANS_INPUT_EsDecode_Term();
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);
    status = CAPTRANS_INPUT_Term();
    CAPTRANS_TEST_CU_ASSERT_STATUS(status, CAPTRANS_STATUS_OK);

    f_stream_handle++;
    f_client_handle++;

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}


/** @brief CAPTRANS_INPUT_TESTsmallBufFileJob_Wrap
  * Configures and runs CAPTRANS for a horizontal file job.
  *
  *  @if REQPRO
  *  \li \b TEST
  *  \li \b REQUIREMENTS
  *  @endif
  *
  */
static void CAPTRANS_INPUT_TESTsimpleSubsFileJobDeliverOn(void)
{
    DIAG_DECLARE_FUNCTION("TEST_simpleSubsFileJobDeliverOn");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    /* Stream type - DVB subtitles. Delivery - enabled. Pes data - f_simple_txt_data */
    CAPTRANS_TEST_PerformSimpleJobSequence(true,
                                          f_stream_handle,
                                          CAPTRANS_TEST_CONTROL_NONE,
                                          SVM_CAPTRANS_ESDECODE_DATA_TYPE_SUBTITLE_FILE,
                                          sizeof(f_simple_txt_data),
                                          f_simple_txt_data,
                                          false);

    /* Wait until all packet data should have been received */
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);
    CAPTRANS_TEST_CheckReceivedPacketData(f_expected_txt_packet_data_01);

    f_stream_handle++;
    f_client_handle++;

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}

/** @brief CAPTRANS_INPUT_TESTsmallBufFileJob_Wrap
  * Configures and runs CAPTRANS for a horizontal file job with small buffers.
  * Main aim is to test the buffer wrap around using CAPTRANS_INPUT_EsDecode_writeSubData
  * correctly wraps data writes to the buffer
  *
  *
  *  @if REQPRO
  *  \li \b TEST
  *  \li \b REQUIREMENTS
  *  @endif
  *
  */
static void CAPTRANS_INPUT_TESTsmallBufFileJob_Wrap(void)
{
    uint32_t new_incoming_file_size = 512U;
    uint32_t new_incoming_file_res  = 190U;

    DIAG_DECLARE_FUNCTION("TEST_smallBufFileJob_Wrap");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    /* Just overide the incoming buffer for text jobs - leave everything else untouched */
    CAPTRANS_TEST_OverrideConfigData(0U, 0U, 0U, 0U, 0U,
                                                    new_incoming_file_size,
                                                    new_incoming_file_res);

    /* Stream type - subtitles file. Delivery - enabled. Pes data - f_simple_txt_data */
    CAPTRANS_TEST_PerformSimpleJobSequence(true,
                                          f_stream_handle,
                                          CAPTRANS_TEST_CONTROL_NONE,
                                          SVM_CAPTRANS_ESDECODE_DATA_TYPE_SUBTITLE_FILE,
                                          sizeof(f_simple_txt_data),
                                          f_simple_txt_data,
                                          false);

    /* Wait until all packet data should have been received */
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);
    CAPTRANS_TEST_CheckReceivedPacketData(f_expected_txt_packet_data_01);

    CAPTRANS_TEST_RestoreConfigData();

    f_stream_handle++;
    f_client_handle++;

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}

void CAPTRANS_INPUT_TESTRegisterEsDecoders(void)
{
    uint32_t l_supported_types = 0U;
    SYSTEM_STATUS l_status = MPM_ESDECODE_STATUS_OK;

    /* Add more types as they become supported */
    l_supported_types  = SVM_CAPTRANS_ESDECODE_DATA_TYPE_DVB_SUBTITLES;
    l_supported_types += SVM_CAPTRANS_ESDECODE_DATA_TYPE_TELETEXT;
    l_supported_types += SVM_CAPTRANS_ESDECODE_DATA_TYPE_SUBTITLE_FILE;
    l_supported_types += SVM_CAPTRANS_ESDECODE_DATA_TYPE_CC_708;

    /* Register callbacks with MPM */
    l_status |= SVM_CAPTRANS_ESDECODE_RegisterMCType(MCM_MEDIACONN_TYPE_TRANSCODE_TO_HTTP,
                                            l_supported_types,
                                            CAPTRANS_INPUT_EsDecode_Open,
                                            CAPTRANS_INPUT_EsDecode_Configure,
                                            CAPTRANS_INPUT_EsDecode_StartFiltering,
                                            CAPTRANS_INPUT_EsDecode_StartDecoding,
                                            CAPTRANS_INPUT_EsDecode_FlushBuffer,
                                            CAPTRANS_INPUT_EsDecode_StopFiltering,
                                            CAPTRANS_INPUT_EsDecode_StopDecoding,
                                            CAPTRANS_INPUT_EsDecode_Close,
                                            &f_comp_handle);

    CU_ASSERT_EQUAL(MPM_ESDECODE_STATUS_OK, l_status);
}

void CAPTRANS_INPUT_TESTUnRegisterEsDecoders(void)
{
    if (SVM_CAPTRANS_ESDECODE_COMP_HANDLE_INVALID != f_comp_handle)
    {
        CU_ASSERT_EQUAL(MPM_ESDECODE_STATUS_OK, SVM_CAPTRANS_ESDECODE_UnRegister(f_comp_handle));
        f_comp_handle = SVM_CAPTRANS_ESDECODE_COMP_HANDLE_INVALID;
    }
}

/** @brief CAPTRANS_INPUT_TESTnoPtsTextJobDeliverOn
  * Configures and runs CAPTRANS for a teletext job that can be delivered.
  * Data has no PTS.
  *
  */
static void CAPTRANS_INPUT_TESTnoPtsTextJobDeliverOn(void)
{
    DIAG_DECLARE_FUNCTION("TEST_noPtsTextJobDeliverOnVbiOn");
    DIAG_LOG_FN_ENTRY(CAPTRANS_TEST_LogID);

    /* Stream type - DVB. Delivery - enabled. Pes data - f_simple_txt_data */
    CAPTRANS_TEST_PerformSimpleJobSequence(true,
                                          f_stream_handle,
                                          CAPTRANS_TEST_CONTROL_NONE,
                                          SVM_CAPTRANS_ESDECODE_DATA_TYPE_DVB_SUBTITLES,
                                          sizeof(f_no_pts_txt_data),
                                          f_no_pts_txt_data,
                                          false);

    /* Wait until all packet data should have been received */
    (void)usleep(CAPTRANS_TEST_TENTH_OF_A_SECOND);
    CAPTRANS_TEST_CheckReceivedPacketData(f_expected_txt_packet_data_02);

    f_stream_handle++;

    DIAG_LOG_FN_EXIT(CAPTRANS_TEST_LogID, 0);
}

