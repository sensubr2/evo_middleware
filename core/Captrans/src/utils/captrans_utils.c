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

#include <semaphore.h>
#include <string.h>
#include <stdint.h>


#include "diag_log.h"
#include "systemitc_api.h"
#include "systemutil_handle.h"
#include "systemutil_tbx.h"
#include "systemutil_tbx_algo.h"
#include "captrans_private_common.h"
#include "captrans_utils.h"
#include "captrans_input.h"
#include "captrans_output.h"

/*lint -save -e553 -e960 -e961 */
#include "zlib.h"
/*lint -restore  */


/*#define CAPTRANS_DEBUG_CONTEXT*/

xint64_t g_captrans_utils_xint64_t_hour;
xint64_t g_captrans_utils_xint64_t_min;
xint64_t g_captrans_utils_xint64_t_sec;

xint64_t g_captrans_utils_xint64_t_STC_max;
xint64_t g_captrans_utils_xint64_t_STC_half_max;


SYSTEMUTIL_HDL_ClientID_t g_captrans_utils_hdl_client_id;
SYSTEMUTIL_CTX_Context g_captrans_utils_ctx;

/*==========================================================================
File scope constant definitions.
=========================================================================*/
#define DEF_MEM_LEVEL    8

#define CAPTRANS_UTILS_MS_PTS_MAX 95443717
#define CAPTRANS_UTILS_HALF_MS_PTS_MAX 47721858U

/*=========================================================================
Private (i.e. file scope) structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/*=========================================================================
File scope function prototypes.
=========================================================================*/

/*=========================================================================
Local (i.e. static ) variables.
=========================================================================*/

static sem_t              f_BufferListSemaphore;
PRIVATE CAPTRANS_UTILS_Buffers f_BufferList;

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/

PRIVATE void *CAPTRANS_UTILS_ThreadMalloc(uint32_t size);
PRIVATE SYSTEM_STATUS CAPTRANS_UTILS_ThreadFree(void *ptr);
PRIVATE int CAPTRANS_UTILS_Thread_PrintMsg(char *msg);
PRIVATE int CAPTRANS_UTILS_Thread_PrintError(char *msg);


static const bool captrans_utils_odd_parity_error[256] =
{
     true, false, false,  true, false,  true,  true, false, false,  true,  true, false,  true, false, false,  true,
    false,  true,  true, false,  true, false, false,  true,  true, false, false,  true, false,  true,  true, false,
    false,  true,  true, false,  true, false, false,  true,  true, false, false,  true, false,  true,  true, false,
     true, false, false,  true, false,  true,  true, false, false,  true,  true, false,  true, false, false,  true,
    false,  true,  true, false,  true, false, false,  true,  true, false, false,  true, false,  true,  true, false,
     true, false, false,  true, false,  true,  true, false, false,  true,  true, false,  true, false, false,  true,
     true, false, false,  true, false,  true,  true, false, false,  true,  true, false,  true, false, false,  true,
    false,  true,  true, false,  true, false, false,  true,  true, false, false,  true, false,  true,  true, false,
    false,  true,  true, false,  true, false, false,  true,  true, false, false,  true, false,  true,  true, false,
     true, false, false,  true, false,  true,  true, false, false,  true,  true, false,  true, false, false,  true,
     true, false, false,  true, false,  true,  true, false, false,  true,  true, false,  true, false, false,  true,
    false,  true,  true, false,  true, false, false,  true,  true, false, false,  true, false,  true,  true, false,
     true, false, false,  true, false,  true,  true, false, false,  true,  true, false,  true, false, false,  true,
    false,  true,  true, false,  true, false, false,  true,  true, false, false,  true, false,  true,  true, false,
    false,  true,  true, false,  true, false, false,  true,  true, false, false,  true, false,  true,  true, false,
     true, false, false,  true, false,  true,  true, false, false,  true,  true, false,  true, false, false,  true,
};


/* hamming 8/4 lookup, bit 7 = bit 6 = bit 5 = bit 4 = error, bits 3-0 = data */
static const uint8_t captrans_ttx_unham8[256] =
{
     0x01U, 0xFFU, 0x01U, 0x01U, 0xFFU, 0x00U, 0x01U, 0xFFU,
     0xFFU, 0x02U, 0x01U, 0xFFU, 0x0AU, 0xFFU, 0xFFU, 0x07U,
     0xFFU, 0x00U, 0x01U, 0xFFU, 0x00U, 0x00U, 0xFFU, 0x00U,
     0x06U, 0xFFU, 0xFFU, 0x0BU, 0xFFU, 0x00U, 0x03U, 0xFFU,
     0xFFU, 0x0CU, 0x01U, 0xFFU, 0x04U, 0xFFU, 0xFFU, 0x07U,
     0x06U, 0xFFU, 0xFFU, 0x07U, 0xFFU, 0x07U, 0x07U, 0x07U,
     0x06U, 0xFFU, 0xFFU, 0x05U, 0xFFU, 0x00U, 0x0DU, 0xFFU,
     0x06U, 0x06U, 0x06U, 0xFFU, 0x06U, 0xFFU, 0xFFU, 0x07U,
     0xFFU, 0x02U, 0x01U, 0xFFU, 0x04U, 0xFFU, 0xFFU, 0x09U,
     0x02U, 0x02U, 0xFFU, 0x02U, 0xFFU, 0x02U, 0x03U, 0xFFU,
     0x08U, 0xFFU, 0xFFU, 0x05U, 0xFFU, 0x00U, 0x03U, 0xFFU,
     0xFFU, 0x02U, 0x03U, 0xFFU, 0x03U, 0xFFU, 0x03U, 0x03U,
     0x04U, 0xFFU, 0xFFU, 0x05U, 0x04U, 0x04U, 0x04U, 0xFFU,
     0xFFU, 0x02U, 0x0FU, 0xFFU, 0x04U, 0xFFU, 0xFFU, 0x07U,
     0xFFU, 0x05U, 0x05U, 0x05U, 0x04U, 0xFFU, 0xFFU, 0x05U,
     0x06U, 0xFFU, 0xFFU, 0x05U, 0xFFU, 0x0EU, 0x03U, 0xFFU,
     0xFFU, 0x0CU, 0x01U, 0xFFU, 0x0AU, 0xFFU, 0xFFU, 0x09U,
     0x0AU, 0xFFU, 0xFFU, 0x0BU, 0x0AU, 0x0AU, 0x0AU, 0xFFU,
     0x08U, 0xFFU, 0xFFU, 0x0BU, 0xFFU, 0x00U, 0x0DU, 0xFFU,
     0xFFU, 0x0BU, 0x0BU, 0x0BU, 0x0AU, 0xFFU, 0xFFU, 0x0BU,
     0x0CU, 0x0CU, 0xFFU, 0x0CU, 0xFFU, 0x0CU, 0x0DU, 0xFFU,
     0xFFU, 0x0CU, 0x0FU, 0xFFU, 0x0AU, 0xFFU, 0xFFU, 0x07U,
     0xFFU, 0x0CU, 0x0DU, 0xFFU, 0x0DU, 0xFFU, 0x0DU, 0x0DU,
     0x06U, 0xFFU, 0xFFU, 0x0BU, 0xFFU, 0x0EU, 0x0DU, 0xFFU,
     0x08U, 0xFFU, 0xFFU, 0x09U, 0xFFU, 0x09U, 0x09U, 0x09U,
     0xFFU, 0x02U, 0x0FU, 0xFFU, 0x0AU, 0xFFU, 0xFFU, 0x09U,
     0x08U, 0x08U, 0x08U, 0xFFU, 0x08U, 0xFFU, 0xFFU, 0x09U,
     0x08U, 0xFFU, 0xFFU, 0x0BU, 0xFFU, 0x0EU, 0x03U, 0xFFU,
     0xFFU, 0x0CU, 0x0FU, 0xFFU, 0x04U, 0xFFU, 0xFFU, 0x09U,
     0x0FU, 0xFFU, 0x0FU, 0x0FU, 0xFFU, 0x0EU, 0x0FU, 0xFFU,
     0x08U, 0xFFU, 0xFFU, 0x05U, 0xFFU, 0x0EU, 0x0DU, 0xFFU,
     0xFFU, 0x0EU, 0x0FU, 0xFFU, 0x0EU, 0x0EU, 0xFFU, 0x0EU
};

/* hamming 24/18 parity check lookup */
static const uint8_t captrans_ttx_hamm24parity_1[256] =
{
    0x00U, 0x21U, 0x22U, 0x03U, 0x23U, 0x02U, 0x01U, 0x20U, 0x24U, 0x05U, 0x06U, 0x27U, 0x07U, 0x26U, 0x25U, 0x04U,
    0x25U, 0x04U, 0x07U, 0x26U, 0x06U, 0x27U, 0x24U, 0x05U, 0x01U, 0x20U, 0x23U, 0x02U, 0x22U, 0x03U, 0x00U, 0x21U,
    0x26U, 0x07U, 0x04U, 0x25U, 0x05U, 0x24U, 0x27U, 0x06U, 0x02U, 0x23U, 0x20U, 0x01U, 0x21U, 0x00U, 0x03U, 0x22U,
    0x03U, 0x22U, 0x21U, 0x00U, 0x20U, 0x01U, 0x02U, 0x23U, 0x27U, 0x06U, 0x05U, 0x24U, 0x04U, 0x25U, 0x26U, 0x07U,
    0x27U, 0x06U, 0x05U, 0x24U, 0x04U, 0x25U, 0x26U, 0x07U, 0x03U, 0x22U, 0x21U, 0x00U, 0x20U, 0x01U, 0x02U, 0x23U,
    0x02U, 0x23U, 0x20U, 0x01U, 0x21U, 0x00U, 0x03U, 0x22U, 0x26U, 0x07U, 0x04U, 0x25U, 0x05U, 0x24U, 0x27U, 0x06U,
    0x01U, 0x20U, 0x23U, 0x02U, 0x22U, 0x03U, 0x00U, 0x21U, 0x25U, 0x04U, 0x07U, 0x26U, 0x06U, 0x27U, 0x24U, 0x05U,
    0x24U, 0x05U, 0x06U, 0x27U, 0x07U, 0x26U, 0x25U, 0x04U, 0x00U, 0x21U, 0x22U, 0x03U, 0x23U, 0x02U, 0x01U, 0x20U,
    0x28U, 0x09U, 0x0AU, 0x2BU, 0x0BU, 0x2AU, 0x29U, 0x08U, 0x0CU, 0x2DU, 0x2EU, 0x0FU, 0x2FU, 0x0EU, 0x0DU, 0x2CU,
    0x0DU, 0x2CU, 0x2FU, 0x0EU, 0x2EU, 0x0FU, 0x0CU, 0x2DU, 0x29U, 0x08U, 0x0BU, 0x2AU, 0x0AU, 0x2BU, 0x28U, 0x09U,
    0x0EU, 0x2FU, 0x2CU, 0x0DU, 0x2DU, 0x0CU, 0x0FU, 0x2EU, 0x2AU, 0x0BU, 0x08U, 0x29U, 0x09U, 0x28U, 0x2BU, 0x0AU,
    0x2BU, 0x0AU, 0x09U, 0x28U, 0x08U, 0x29U, 0x2AU, 0x0BU, 0x0FU, 0x2EU, 0x2DU, 0x0CU, 0x2CU, 0x0DU, 0x0EU, 0x2FU,
    0x0FU, 0x2EU, 0x2DU, 0x0CU, 0x2CU, 0x0DU, 0x0EU, 0x2FU, 0x2BU, 0x0AU, 0x09U, 0x28U, 0x08U, 0x29U, 0x2AU, 0x0BU,
    0x2AU, 0x0BU, 0x08U, 0x29U, 0x09U, 0x28U, 0x2BU, 0x0AU, 0x0EU, 0x2FU, 0x2CU, 0x0DU, 0x2DU, 0x0CU, 0x0FU, 0x2EU,
    0x29U, 0x08U, 0x0BU, 0x2AU, 0x0AU, 0x2BU, 0x28U, 0x09U, 0x0DU, 0x2CU, 0x2FU, 0x0EU, 0x2EU, 0x0FU, 0x0CU, 0x2DU,
    0x0CU, 0x2DU, 0x2EU, 0x0FU, 0x2FU, 0x0EU, 0x0DU, 0x2CU, 0x28U, 0x09U, 0x0AU, 0x2BU, 0x0BU, 0x2AU, 0x29U, 0x08U
};

static const uint8_t captrans_ttx_hamm24parity_2[256] =
{
    0x00U, 0x29U, 0x2AU, 0x03U, 0x2BU, 0x02U, 0x01U, 0x28U, 0x2CU, 0x05U, 0x06U, 0x2FU, 0x07U, 0x2EU, 0x2DU, 0x04U,
    0x2DU, 0x04U, 0x07U, 0x2EU, 0x06U, 0x2FU, 0x2CU, 0x05U, 0x01U, 0x28U, 0x2BU, 0x02U, 0x2AU, 0x03U, 0x00U, 0x29U,
    0x2EU, 0x07U, 0x04U, 0x2DU, 0x05U, 0x2CU, 0x2FU, 0x06U, 0x02U, 0x2BU, 0x28U, 0x01U, 0x29U, 0x00U, 0x03U, 0x2AU,
    0x03U, 0x2AU, 0x29U, 0x00U, 0x28U, 0x01U, 0x02U, 0x2BU, 0x2FU, 0x06U, 0x05U, 0x2CU, 0x04U, 0x2DU, 0x2EU, 0x07U,
    0x2FU, 0x06U, 0x05U, 0x2CU, 0x04U, 0x2DU, 0x2EU, 0x07U, 0x03U, 0x2AU, 0x29U, 0x00U, 0x28U, 0x01U, 0x02U, 0x2BU,
    0x02U, 0x2BU, 0x28U, 0x01U, 0x29U, 0x00U, 0x03U, 0x2AU, 0x2EU, 0x07U, 0x04U, 0x2DU, 0x05U, 0x2CU, 0x2FU, 0x06U,
    0x01U, 0x28U, 0x2BU, 0x02U, 0x2AU, 0x03U, 0x00U, 0x29U, 0x2DU, 0x04U, 0x07U, 0x2EU, 0x06U, 0x2FU, 0x2CU, 0x05U,
    0x2CU, 0x05U, 0x06U, 0x2FU, 0x07U, 0x2EU, 0x2DU, 0x04U, 0x00U, 0x29U, 0x2AU, 0x03U, 0x2BU, 0x02U, 0x01U, 0x28U,
    0x30U, 0x19U, 0x1AU, 0x33U, 0x1BU, 0x32U, 0x31U, 0x18U, 0x1CU, 0x35U, 0x36U, 0x1FU, 0x37U, 0x1EU, 0x1DU, 0x34U,
    0x1DU, 0x34U, 0x37U, 0x1EU, 0x36U, 0x1FU, 0x1CU, 0x35U, 0x31U, 0x18U, 0x1BU, 0x32U, 0x1AU, 0x33U, 0x30U, 0x19U,
    0x1EU, 0x37U, 0x34U, 0x1DU, 0x35U, 0x1CU, 0x1FU, 0x36U, 0x32U, 0x1BU, 0x18U, 0x31U, 0x19U, 0x30U, 0x33U, 0x1AU,
    0x33U, 0x1AU, 0x19U, 0x30U, 0x18U, 0x31U, 0x32U, 0x1BU, 0x1FU, 0x36U, 0x35U, 0x1CU, 0x34U, 0x1DU, 0x1EU, 0x37U,
    0x1FU, 0x36U, 0x35U, 0x1CU, 0x34U, 0x1DU, 0x1EU, 0x37U, 0x33U, 0x1AU, 0x19U, 0x30U, 0x18U, 0x31U, 0x32U, 0x1BU,
    0x32U, 0x1BU, 0x18U, 0x31U, 0x19U, 0x30U, 0x33U, 0x1AU, 0x1EU, 0x37U, 0x34U, 0x1DU, 0x35U, 0x1CU, 0x1FU, 0x36U,
    0x31U, 0x18U, 0x1BU, 0x32U, 0x1AU, 0x33U, 0x30U, 0x19U, 0x1DU, 0x34U, 0x37U, 0x1EU, 0x36U, 0x1FU, 0x1CU, 0x35U,
    0x1CU, 0x35U, 0x36U, 0x1FU, 0x37U, 0x1EU, 0x1DU, 0x34U, 0x30U, 0x19U, 0x1AU, 0x33U, 0x1BU, 0x32U, 0x31U, 0x18U
};

static const uint8_t captrans_ttx_hamm24parity_3[256] =
{
    0x3FU, 0x0EU, 0x0DU, 0x3CU, 0x0CU, 0x3DU, 0x3EU, 0x0FU, 0x0BU, 0x3AU, 0x39U, 0x08U, 0x38U, 0x09U, 0x0AU, 0x3BU,
    0x0AU, 0x3BU, 0x38U, 0x09U, 0x39U, 0x08U, 0x0BU, 0x3AU, 0x3EU, 0x0FU, 0x0CU, 0x3DU, 0x0DU, 0x3CU, 0x3FU, 0x0EU,
    0x09U, 0x38U, 0x3BU, 0x0AU, 0x3AU, 0x0BU, 0x08U, 0x39U, 0x3DU, 0x0CU, 0x0FU, 0x3EU, 0x0EU, 0x3FU, 0x3CU, 0x0DU,
    0x3CU, 0x0DU, 0x0EU, 0x3FU, 0x0FU, 0x3EU, 0x3DU, 0x0CU, 0x08U, 0x39U, 0x3AU, 0x0BU, 0x3BU, 0x0AU, 0x09U, 0x38U,
    0x08U, 0x39U, 0x3AU, 0x0BU, 0x3BU, 0x0AU, 0x09U, 0x38U, 0x3CU, 0x0DU, 0x0EU, 0x3FU, 0x0FU, 0x3EU, 0x3DU, 0x0CU,
    0x3DU, 0x0CU, 0x0FU, 0x3EU, 0x0EU, 0x3FU, 0x3CU, 0x0DU, 0x09U, 0x38U, 0x3BU, 0x0AU, 0x3AU, 0x0BU, 0x08U, 0x39U,
    0x3EU, 0x0FU, 0x0CU, 0x3DU, 0x0DU, 0x3CU, 0x3FU, 0x0EU, 0x0AU, 0x3BU, 0x38U, 0x09U, 0x39U, 0x08U, 0x0BU, 0x3AU,
    0x0BU, 0x3AU, 0x39U, 0x08U, 0x38U, 0x09U, 0x0AU, 0x3BU, 0x3FU, 0x0EU, 0x0DU, 0x3CU, 0x0CU, 0x3DU, 0x3EU, 0x0FU,
    0x1FU, 0x2EU, 0x2DU, 0x1CU, 0x2CU, 0x1DU, 0x1EU, 0x2FU, 0x2BU, 0x1AU, 0x19U, 0x28U, 0x18U, 0x29U, 0x2AU, 0x1BU,
    0x2AU, 0x1BU, 0x18U, 0x29U, 0x19U, 0x28U, 0x2BU, 0x1AU, 0x1EU, 0x2FU, 0x2CU, 0x1DU, 0x2DU, 0x1CU, 0x1FU, 0x2EU,
    0x29U, 0x18U, 0x1BU, 0x2AU, 0x1AU, 0x2BU, 0x28U, 0x19U, 0x1DU, 0x2CU, 0x2FU, 0x1EU, 0x2EU, 0x1FU, 0x1CU, 0x2DU,
    0x1CU, 0x2DU, 0x2EU, 0x1FU, 0x2FU, 0x1EU, 0x1DU, 0x2CU, 0x28U, 0x19U, 0x1AU, 0x2BU, 0x1BU, 0x2AU, 0x29U, 0x18U,
    0x28U, 0x19U, 0x1AU, 0x2BU, 0x1BU, 0x2AU, 0x29U, 0x18U, 0x1CU, 0x2DU, 0x2EU, 0x1FU, 0x2FU, 0x1EU, 0x1DU, 0x2CU,
    0x1DU, 0x2CU, 0x2FU, 0x1EU, 0x2EU, 0x1FU, 0x1CU, 0x2DU, 0x29U, 0x18U, 0x1BU, 0x2AU, 0x1AU, 0x2BU, 0x28U, 0x19U,
    0x1EU, 0x2FU, 0x2CU, 0x1DU, 0x2DU, 0x1CU, 0x1FU, 0x2EU, 0x2AU, 0x1BU, 0x18U, 0x29U, 0x19U, 0x28U, 0x2BU, 0x1AU,
    0x2BU, 0x1AU, 0x19U, 0x28U, 0x18U, 0x29U, 0x2AU, 0x1BU, 0x1FU, 0x2EU, 0x2DU, 0x1CU, 0x2CU, 0x1DU, 0x1EU, 0x2FU
};

 /* hamming 24/18 bit to correct bit 18 = erro, bits 17-0 = correction */
static const uint32_t captrans_ttx_hamm24correct[64] =
{
    0x00000U, 0x40000U, 0x40000U, 0x40000U, 0x40000U, 0x40000U, 0x40000U, 0x40000U,
    0x40000U, 0x40000U, 0x40000U, 0x40000U, 0x40000U, 0x40000U, 0x40000U, 0x40000U,
    0x40000U, 0x40000U, 0x40000U, 0x40000U, 0x40000U, 0x40000U, 0x40000U, 0x40000U,
    0x40000U, 0x40000U, 0x40000U, 0x40000U, 0x40000U, 0x40000U, 0x40000U, 0x40000U,
    0x00000U, 0x00000U, 0x00000U, 0x00001U, 0x00000U, 0x00002U, 0x00004U, 0x00008U,
    0x00000U, 0x00010U, 0x00020U, 0x00040U, 0x00080U, 0x00100U, 0x00200U, 0x00400U,
    0x00000U, 0x00800U, 0x01000U, 0x02000U, 0x04000U, 0x08000U, 0x10000U, 0x20000U,
    0x40000U, 0x40000U, 0x40000U, 0x40000U, 0x40000U, 0x40000U, 0x40000U, 0x40000U
};

/** brief CAPTRANS_UTILS_OddParityError
 *  return true if odd-parity error, else return false
 */
bool CAPTRANS_UTILS_OddParityError(uint8_t data)
{
    return captrans_utils_odd_parity_error[data];
}

/** brief CAPTRANS_UTILS_hamm8_4
 *  hamming 8/4 correction for 4 bit number
 *  Sets error to true on error
 *  Caller should set error to false before calling
 */
uint8_t CAPTRANS_UTILS_hamm8_4(const uint8_t *p, bool *error)
{
    uint8_t  c = captrans_ttx_unham8[ p[0] ];

    if (c & 0x40U)
    {
        *error = true;
    }
    return c & 0x0FU;
}

/** brief CAPTRANS_UTILS_hamm16_8
 *  2x(hamming 8/4 correction) for 8 bit number
 *  Sets error to true on error
 *  Caller should set error to false before calling
 */
uint8_t CAPTRANS_UTILS_hamm16_8(const uint8_t *p, bool *error)
{
    uint8_t  a = captrans_ttx_unham8[ p[0] ];
    uint8_t  b = captrans_ttx_unham8[ p[1] ];

    if((a|b) & 0x40U)
    {
        *error = true;
    }
    return (((b & 0x0FU) * 16U) + (a & 0x0FU));
}

/** brief CAPTRANS_UTILS_hamm24_18_18
 *  hamming 24/18 correction for 18 bit number
 *  Sets error to true on error
 *  Caller should set error to false before calling
 */
uint32_t CAPTRANS_UTILS_hamm24_18(const uint8_t *p, bool *error)
{
    uint8_t a;
    uint8_t b;
    uint8_t c;
    uint8_t parity;
    uint32_t val;

    a = p[0];
    b = p[1];
    c = p[2];

    parity =    captrans_ttx_hamm24parity_1[a] ^
                captrans_ttx_hamm24parity_2[b] ^
                captrans_ttx_hamm24parity_3[c];

    if (captrans_ttx_hamm24correct[parity] & 0x40000U)
    {
        *error = true;
    }

    /* data = byte 2 bits 6-0, byte 1 bits 6-0, byte 0 bits 6-4, 2 */
    val = (((uint32_t)c & 0x7FU) << 11U) | (((uint32_t)b & 0x7FU) << 4U) | (((uint32_t)a >> 3U) & 0x0EU) | (((uint32_t)a >> 2U) &  0x01U);
    return ((val^captrans_ttx_hamm24correct[parity]) & 0x3FFFFU);
}


/*===========================================================================*/
/**  @brief Creates utility context.
  *
  *  @return CAPTRANS_STATUS_OK if successful
  *  @return CAPTRANS_STATUS_NOT_OK otherwise
  *
  *  @pre  None
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_UTILS_Init(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEM_STATUS l_status = CAPTRANS_STATUS_OK;
    uint32_t ulBufferCount = 0U;

    DIAG_DECLARE_FUNCTION("CAPTRANS_UTILS_Init");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    g_captrans_utils_xint64_t_hour = i32_to_xint64_t(0,60U*60U*1000U);
    g_captrans_utils_xint64_t_min = i32_to_xint64_t(0,60U*1000U);
    g_captrans_utils_xint64_t_sec = i32_to_xint64_t(0,1000U);

    g_captrans_utils_xint64_t_STC_max = i32_to_xint64_t(1,0xFFFFFFFFU);
    g_captrans_utils_xint64_t_STC_half_max = i32_to_xint64_t(0,0xFFFFFFFFU);

    l_status |= SYSTEMUTIL_CTX_ContextCreate(&g_captrans_utils_ctx,
                                         CAPTRANS_UTILS_ThreadMalloc,
                                         CAPTRANS_UTILS_ThreadFree,
                                         CAPTRANS_UTILS_Thread_PrintMsg,
                                         CAPTRANS_UTILS_Thread_PrintError);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to initialise CTX context for threads"));
    }

    l_status |= SYSTEMUTIL_HDL_CreateClient(&g_captrans_utils_hdl_client_id, g_captrans_utils_ctx);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to create handle client id"));
    }

    (void)sem_init(&f_BufferListSemaphore,0,1U);

    (void)sem_wait(&f_BufferListSemaphore);

    for (ulBufferCount = 0U; ulBufferCount < CAPTRANS_UTILS_BUFFER_MAX_NUMBER_OF_MANAGED_BUFFERS; ulBufferCount++)
    {
        CAPTRANS_MEMSET(&f_BufferList.atBufferData[ulBufferCount],
               0,
               sizeof(CAPTRANS_UTILS_Buffer));

        f_BufferList.atBufferData[ulBufferCount].bInUse = false;
    }

    f_BufferList.ulNumberBuffersRegistered = 0U;

    (void) sem_post(&f_BufferListSemaphore);

    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);

    return status;
}


/*===========================================================================*/
/**  @brief Destroys the utils context.
  *
  *  @return CAPTRANS_STATUS_OK if successful
  *  @return CAPTRANS_STATUS_NOT_OK otherwise
  *
  *  @pre  None
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_UTILS_Term(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEM_STATUS l_status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_UTILS_Term");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    l_status |= SYSTEMUTIL_HDL_DestroyClient(g_captrans_utils_hdl_client_id);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to destroy handle client id"));
    }

    l_status |= SYSTEMUTIL_CTX_ContextDestroy(g_captrans_utils_ctx);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to destroy CTX context for threads"));
    }

    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        status = CAPTRANS_STATUS_OK;
    }

    (void)sem_wait(&f_BufferListSemaphore);
    (void)sem_destroy(&f_BufferListSemaphore);

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief Maps a CAPTRANS status to an MPM_ESDECODE status. Unrecognised
  *  statuses are mapped as MPM_ESDECODE_STATUS_NOT_OK
  *
  *  @param[in]  c_status - the CAPTRANS_STATUS value
  *  @param[out] m_status - the MPM_ESDECODE_STATUS value
  */
/*===========================================================================*/
void CAPTRANS_UTILS_MapCaptransStatusToMpm(SYSTEM_STATUS c_status,
                                                  SYSTEM_STATUS *m_status)
{
    switch (c_status)
    {
        case CAPTRANS_STATUS_OK:
            *m_status = MPM_ESDECODE_STATUS_OK;
            break;

        case CAPTRANS_STATUS_PARAMETER_ERROR:
            *m_status = MPM_ESDECODE_STATUS_PARAMETER_ERROR;
            break;

        case CAPTRANS_STATUS_HARDWARE_ERROR:
            *m_status = MPM_ESDECODE_STATUS_HARDWARE_ERROR;
            break;

        case CAPTRANS_STATUS_NOT_OK:
        default:
            *m_status = MPM_ESDECODE_STATUS_NOT_OK;
            break;
    }
}


/*===========================================================================*/
/**  @brief malloc function passed to SYSTEMUTIL for thread creation.
  *  @param[in] size.
  *
  *  @return Address of malloc'd memory.
  */
/*===========================================================================*/
PRIVATE void *CAPTRANS_UTILS_ThreadMalloc(uint32_t size)
{
    void * ptr;
    DIAG_DECLARE_FUNCTION("CAPTRANS_UTILS_ThreadMalloc");

    ptr = CAPTRANS_ALLOC(size);
#ifdef CAPTRANS_DEBUG_CONTEXT
    DIAG_LOG_INFO(CAPTRANS_LogID, ("Alloc %u bytes = %p", size, ptr));
#endif
    return ptr;
}


/*===========================================================================*/
/**  @brief free function passed to SYSTEMUTIL for thread destruction
  *  @param[in] ptr
  *
  *  @return SYSTEM_STATUS
  */
/*===========================================================================*/
PRIVATE SYSTEM_STATUS CAPTRANS_UTILS_ThreadFree(void *ptr)
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_UTILS_ThreadFree");
#ifdef CAPTRANS_DEBUG_CONTEXT
    DIAG_LOG_INFO(CAPTRANS_LogID, ("Free %p", ptr));
#endif
    return CAPTRANS_FREE(ptr);
}

/*===========================================================================*/
/**  @brief DIAG function passed to SYSTEMUTIL for thread related messages.
  *  @param[in] msg.
  *
  *  @return 0
  */
/*===========================================================================*/
PRIVATE int CAPTRANS_UTILS_Thread_PrintMsg(char *msg)
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_UTILS_ThreadPrintMsg");
    CAPTRANS_ARG_COULD_BE_CONST(msg);
    DIAG_LOG_INFO(CAPTRANS_LogID, ("%s", msg));
    return 0;
}


/*===========================================================================*/
/**  @brief DIAG function passed to SYSTEMUTIL for thread related error messages.
  *  @param[in] msg.
  *
  *  @return 0
  */
/*===========================================================================*/
PRIVATE int CAPTRANS_UTILS_Thread_PrintError(char *msg)
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_UTILS_Thread_PrintError");
    CAPTRANS_ARG_COULD_BE_CONST(msg);
    DIAG_LOG_ERROR(CAPTRANS_LogID, ("%s", msg));
    return 0;
}


/*===========================================================================*/
/**  @brief Calls the standard SYSTEMUTIL routines to create threads for CAPTRANS
  *   @param[in] thread        thread identifier
  *   @param[in] thread_name   thread name
  *   @param[in] start_routine thread routine
  *   @param[in] *arg          Arguments to be passed to thread routine
  *   @param[in] detatch_state Initial state of the thread
  *
  *   @return returns #CAPTRANS_STATUS_OK or #CAPTRANS_STATUS_NOT_OK
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_UTILS_ThreadCreate(SYSTEMUTIL_THR_Thread_t  *thread,
                                          const char *             thread_name,
                                          void *(*start_routine)(void* args),
                                          void                     *arg,
                                          uint32_t                 detatch_state)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEM_STATUS l_status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_UTILS_ThreadCreate");

    l_status |= SYSTEMUTIL_THR_InitThreadParamFromConfigFile(thread, "captrans.cfg", thread_name);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to initialise thread"));
    }

    l_status |= SYSTEMUTIL_THR_SetDetachState(thread, detatch_state);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to initialise thread to detatched/joinable state"));
    }

    l_status |= SYSTEMUTIL_THR_Create(thread, thread_name, start_routine, arg, g_captrans_utils_ctx);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to create thread"));
    }

    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        status = CAPTRANS_STATUS_OK;
    }

    return (status);
}



/*===========================================================================*/
/**  @brief A utility to perform a sem_timedwait on the given semaphore.
  *
  *  @param[in]  sem_to_wait - pointer to semaphore to be waited for.
  *  @param[in]  max_wait - max time to wait in seconds.
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion,
  *  @return CAPTRANS_STATUS_NOT_OK on any error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_UTILS_SemTimedWait(sem_t *sem_to_wait, int max_wait)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    struct timespec timeout;

    DIAG_DECLARE_FUNCTION("CAPTRANS_UTILS_SemTimedWait");

    (void)clock_gettime(CLOCK_REALTIME, &timeout);
    timeout.tv_sec += (time_t)max_wait;

    if (sem_timedwait(sem_to_wait, &timeout) != CAPTRANS_POSIX_OK)
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("Failed to get sem"));
        status = CAPTRANS_STATUS_NOT_OK;
    }

    return status;
}

/*****************************************************************************/
/**                                                                         **/
/**                         Generic Buffer Utilities                        **/
/**                                                                         **/
/*****************************************************************************/

/*===========================================================================*/
/**  @brief A routine to copy the specified number of bytes from the given
  *  source index of the given circular buffer. The bytes are written linearly
  *  to the dest_addr. No checking is done to see if the source index is valid
  *  and the buffer read/write pointers are not altered in any way.
  *
  *  @param[in] buffer - the buffer from which the bytes are to be copied.
  *  @param[in] source_index - the start index in the buffer from which the
  *             bytes are to be read.
  *  @param[in] dest_addr - the address to which the bytes are to be copied.
  *  @param[in] num_bytes - how many bytes are to be copied.
  */
/*===========================================================================*/
void CAPTRANS_UTILS_CopyCircBytesToLinear(const CAPTRANS_UTILS_CIRCULAR_BUFFER *buffer,
                                   uint32_t source_index,
                                   uint8_t *dest_addr,
                                   uint32_t num_bytes)
{
    uint32_t bytes_to_end_of_buffer;
    uint32_t unwrapped_bytes;
    uint32_t wrapped_bytes;

    /* Calculate how many bytes there are to the end of the buffer */
    bytes_to_end_of_buffer = (buffer->size - source_index);

    if (bytes_to_end_of_buffer >= num_bytes)
    {
        unwrapped_bytes = num_bytes;
        wrapped_bytes = 0U;
    }
    else
    {
        unwrapped_bytes = bytes_to_end_of_buffer;
        wrapped_bytes = num_bytes - unwrapped_bytes;
    }

    /* Copy data linearly to given address - assumes that caller has allocated memory! */
    (void)CAPTRANS_MEMCPY((void *)dest_addr, (void *)&(buffer->base[source_index]), (size_t)unwrapped_bytes);
    (void)CAPTRANS_MEMCPY((void *)&(dest_addr[unwrapped_bytes]), (void *)buffer->base, (size_t)wrapped_bytes);
}


/*===========================================================================*/
/**  @brief A routine to calculate the index of the point in the supplied
  *  buffer which is at "offset" bytes beyond the supplied start_index.
  *
  *  @param[in] buffer - the buffer to be used for the calculation.
  *  @param[in] start_index - the index to be used as the base point.
  *  @param[in] offset - the offset from the start_index for which the output
  *             index is to be calculated.
  *
  *  @return The index at the given offset from the supplied start_index.
  */
/*===========================================================================*/
uint32_t CAPTRANS_UTILS_CalculateBufferOffsetIndex(const CAPTRANS_UTILS_CIRCULAR_BUFFER *buffer,
                                            uint32_t start_index,
                                            uint32_t offset)
{
    uint32_t out_index;
    uint32_t bytes_to_end_of_buffer;

    bytes_to_end_of_buffer = (buffer->size - start_index);

    if (offset < bytes_to_end_of_buffer)
    {
        out_index = (start_index + offset);
    }
    else
    {
        out_index = (offset - bytes_to_end_of_buffer);
    }

    return out_index;
}


/*===========================================================================*/
/**  @brief A utility to calculate the number of free bytes in the supplied
  *  buffer. Note that 1 byte is always subtracted from the result to prevent
  *  any calling functions from filling a buffer to the point that the write
  *  pointer == the read pointer. In a CAPTRANS_UTILS_CIRCULAR_BUFFER that situation
  *  is intended to be interpreted as an empty buffer.
  *
  *  @param[in] buffer - the buffer to be used for the calculation
  *
  *  @return The number of free bytes
  */
/*===========================================================================*/
uint32_t CAPTRANS_UTILS_CalculateBufferFreeSpace(const CAPTRANS_UTILS_CIRCULAR_BUFFER *buffer)
{
    uint32_t bytes_to_end_of_buffer;
    uint32_t free_space;

    bytes_to_end_of_buffer = (buffer->size - buffer->write_pos);

    if (buffer->write_pos < buffer->read_pos)
    {
        free_space = (buffer->read_pos - buffer->write_pos);
    }
    else
    {
        free_space = (bytes_to_end_of_buffer + buffer->read_pos);
    }

    /* Need 1 free byte to prevent buffer full/empty confusion when indices are equal */
    free_space--;

    return free_space;
}


/*--------------------------------------------------------------------------
Function Name: CAPTRANS_UTILS_BufferCreate
*/
CAPTRANS_STATUS CAPTRANS_UTILS_BufferCreate(uint32_t                   ulBufferSize,
                                       uint32_t                   ulReserveSize,
                                       uint8_t                   *pubData,
                                       CAPTRANS_UTILS_Buffer* *ptBufferData)
{
    CAPTRANS_STATUS status = CAPTRANS_STATUS_OK;

    if ((ulReserveSize < ulBufferSize) &&
        (pubData       != NULL)        &&
        (ptBufferData  != NULL))
    {
        uint32_t   ulBufferCount  = 0U;

        CAPTRANS_UTILS_Buffer *ptFreeBufferInstance = NULL;

        do
        {
            (void)sem_wait(&f_BufferListSemaphore);

            if (f_BufferList.atBufferData[ulBufferCount].bInUse == false)
            {
                /* Found a free  buffer, so store address and break out of the loop. */
                ptFreeBufferInstance = &f_BufferList.atBufferData[ulBufferCount];

                f_BufferList.ulNumberBuffersRegistered++;
            }

            (void) sem_post(&f_BufferListSemaphore);

            ulBufferCount++;

        } while ((ptFreeBufferInstance == NULL) && (ulBufferCount < CAPTRANS_UTILS_BUFFER_MAX_NUMBER_OF_MANAGED_BUFFERS));

        if (ptFreeBufferInstance != NULL)
        {
            *ptBufferData = ptFreeBufferInstance;

            /* Populate buffer data instance. */
            ptFreeBufferInstance->pubBufferStartPtr     = pubData;
            ptFreeBufferInstance->ulTotalBufferSize     = ulBufferSize;
            ptFreeBufferInstance->ulUsableBufferSize    = (ulBufferSize - ulReserveSize);
            ptFreeBufferInstance->ulReserveBufferSize   = ulReserveSize;
            ptFreeBufferInstance->pubBufferEndPtr       = &pubData[ptFreeBufferInstance->ulUsableBufferSize];
            ptFreeBufferInstance->bInUse = true;

            /* Clear the buffer. */
            ptFreeBufferInstance->ulBufferBytesUsed = 0U;
            ptFreeBufferInstance->ulBufferBytesFree = ptFreeBufferInstance->ulUsableBufferSize;
            ptFreeBufferInstance->ulPeekOffset = ptFreeBufferInstance->ulReadOffset;
        }
        else
        {
            /* Failed to find a free slot. Max number of managed buffers reached. */
            status = CAPTRANS_STATUS_NOT_OK;
        }
    }
    else
    {
        /* Invalid parameter. */
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }

    return status;
}

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_UTILS_BufferDestroy
*/
CAPTRANS_STATUS CAPTRANS_UTILS_BufferDestroy(CAPTRANS_UTILS_Buffer* ptBufferData)
{
    CAPTRANS_STATUS status = CAPTRANS_STATUS_OK;

    if (ptBufferData != NULL)
    {
        /* Check if buffer instance is in use. */
        if (ptBufferData->bInUse == true)
        {
            /* Reset buffer object. */
            ptBufferData->bInUse = false;

            CAPTRANS_MEMSET(ptBufferData, 0, sizeof(CAPTRANS_UTILS_Buffer));

            (void)sem_wait(&f_BufferListSemaphore);

            f_BufferList.ulNumberBuffersRegistered--;

            (void) sem_post(&f_BufferListSemaphore);

        }
        else
        {
                /* Invalid buffer instance. */
                status = CAPTRANS_STATUS_NOT_OK;
        }
    }
    else
    {
        /* Invalid data. */
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }

    return status;
}

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_UTILS_BufferClear
*/
CAPTRANS_STATUS CAPTRANS_UTILS_BufferClear(CAPTRANS_UTILS_Buffer* ptBufferData)
{
    CAPTRANS_STATUS status = CAPTRANS_STATUS_OK;

    if (ptBufferData != NULL)
    {
        ptBufferData->ulBufferBytesUsed = 0U;
        ptBufferData->ulBufferBytesFree = ptBufferData->ulUsableBufferSize;

            /* Reset buffer instance data. */
        ptBufferData->ulPeekOffset = ptBufferData->ulReadOffset;

    }
    else
    {
        /* Invalid data. */
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }

    return status;
}


/*--------------------------------------------------------------------------
Function Name: CAPTRANS_UTILS_BufferResetPeekPtr
*/
CAPTRANS_STATUS CAPTRANS_UTILS_BufferResetPeekPtr(CAPTRANS_UTILS_Buffer* ptBufferData)
{
    CAPTRANS_STATUS status = CAPTRANS_STATUS_OK;

    if (ptBufferData != NULL)
    {
        if (ptBufferData->pubBufferStartPtr != NULL)
        {
            ptBufferData->ulPeekOffset = ptBufferData->ulReadOffset;
            ptBufferData->ulBytesAlreadyPeeked = 0U;
        }
        else
        {
            /* Bad buffer data. */
            status = CAPTRANS_STATUS_NOT_OK;
        }
    }
    else
    {
        /* Invalid data. */
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }

    return status;
}

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_UTILS_BufferPeekReadByte
*/
CAPTRANS_STATUS CAPTRANS_UTILS_BufferPeekReadByte(CAPTRANS_UTILS_Buffer* ptBufferData,
                                             uint8_t                            **ppubDataBytePtr)
{
    CAPTRANS_STATUS status = CAPTRANS_STATUS_OK;

    if ((ptBufferData != NULL) &&
        (ppubDataBytePtr != NULL))
    {
        if (ptBufferData->pubBufferStartPtr != NULL)
        {
            /* Verify that we have not already peeked all bytes since last peek update. */
            if (ptBufferData->ulBytesAlreadyPeeked < ptBufferData->ulBufferBytesUsed)
            {
                /* Point to the byte that needs to be read. */
                *ppubDataBytePtr = &ptBufferData->pubBufferStartPtr[ptBufferData->ulPeekOffset];

                /* Update peek pointer and read bytes value. */
                ptBufferData->ulPeekOffset++;
                ptBufferData->ulBytesAlreadyPeeked++;

                if (ptBufferData->ulPeekOffset >= ptBufferData->ulUsableBufferSize)
                {
                    /* Wrap pointer to the beginning of the buffer. */
                    /* Note: Wrap to start of the buffer plus the number of bytes beyond the end we have overlap. */

                    ptBufferData->ulPeekOffset -= ptBufferData->ulUsableBufferSize;
                }
            }
            else
            {
                /* Bytes have already been peeked. */
                status = CAPTRANS_STATUS_NOT_OK;
            }
        }
        else
        {
            /* Bad buffer data. */
            status = CAPTRANS_STATUS_NOT_OK;
        }
    }
    else
    {
        /* Invalid data. */
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }

    return status;
}

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_UTILS_BufferRead
*/
CAPTRANS_STATUS CAPTRANS_UTILS_BufferRead(CAPTRANS_UTILS_Buffer* ptBufferData,
                                            uint32_t                 ulBytesToRead,
                                     uint8_t                            **ppubDataPtr)
{
    CAPTRANS_STATUS status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_UTILS_BufferRead");

    if ((ptBufferData  != NULL) &&
        (ulBytesToRead != 0U)    &&
        (ppubDataPtr  != NULL)  &&
        (ptBufferData->pubBufferStartPtr != NULL))
    {
        ptBufferData->ulPeekOffset = ptBufferData->ulReadOffset;
        ptBufferData->ulBytesAlreadyPeeked = 0U;

        /* Ensure bytes to read is less then reserve size. */
        if (ulBytesToRead <= ptBufferData->ulReserveBufferSize)
        {
            if ((ulBytesToRead + ptBufferData->ulBytesAlreadyPeeked) <= ptBufferData->ulBufferBytesUsed)
            {
                /* Check if chunk of data does beyond end of usable section. */
                if ((ptBufferData->ulPeekOffset + ulBytesToRead) >= ptBufferData->ulUsableBufferSize)
                {
                    /* We have read past the end, fill reserve with start buffer data to create a wrapping. */
                    (void)CAPTRANS_MEMCPY((void*)ptBufferData->pubBufferEndPtr,
                            (void*)ptBufferData->pubBufferStartPtr,
                            (size_t)ptBufferData->ulReserveBufferSize);
                }

                /* Point to data to read and update peek pointer. */
                *ppubDataPtr = &ptBufferData->pubBufferStartPtr[ptBufferData->ulPeekOffset];
                ptBufferData->ulPeekOffset += ulBytesToRead;

                /* If peek pointer is beyond usable region wrap around. */
                if (ptBufferData->ulPeekOffset >= ptBufferData->ulUsableBufferSize)
                {
                    ptBufferData->ulPeekOffset -= ptBufferData->ulUsableBufferSize;
                }

                ptBufferData->ulBytesAlreadyPeeked += ulBytesToRead;
            }
            else
            {
                /* Bytes to read is more then whats available or data bytes have already been peeked. */
                status = CAPTRANS_STATUS_NOT_OK;
            }
        }
        else
        {
            /* Data requested is more then reserve size. Wrapping will not work. */
            status = CAPTRANS_STATUS_NOT_OK;
        }

        if (status == CAPTRANS_STATUS_OK)
        {
            ptBufferData->ulReadOffset = ptBufferData->ulPeekOffset;
            if ((ptBufferData->ulBufferBytesFree + ptBufferData->ulBytesAlreadyPeeked) > ptBufferData->ulUsableBufferSize)
            {
                DIAG_LOG_ERROR(CAPTRANS_LogID, ("Trying to free so many bytes that free takes value bigger than total buffer!"));
            }
            ptBufferData->ulBufferBytesFree += ptBufferData->ulBytesAlreadyPeeked;
            if (ptBufferData->ulBufferBytesUsed < ptBufferData->ulBytesAlreadyPeeked)
            {
                DIAG_LOG_ERROR(CAPTRANS_LogID, ("Trying to decrease number of bytes used by more than have been used in total!"));
            }
            ptBufferData->ulBufferBytesUsed -= ptBufferData->ulBytesAlreadyPeeked;
            ptBufferData->ulBytesAlreadyPeeked = 0U;
        }
        else
        {
            /* Failed to read. */
            status = CAPTRANS_STATUS_NOT_OK;
        }
    }
    else
    {
        /* Invalid data. */
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }

    return status;
}

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_UTILS_BufferWrite
*/
CAPTRANS_STATUS CAPTRANS_UTILS_BufferWrite(CAPTRANS_UTILS_Buffer* ptBufferData,
                                             uint32_t                 ulBytesToWrite,
                                             const uint8_t                 *pubDataToWrite)
{
    uint8_t *pubPost;
    uint8_t *pubPostWrap;
    uint32_t ulPostLen;
    uint32_t ulPostWrapLen;
    CAPTRANS_STATUS status = CAPTRANS_STATUS_OK;

    if ((ptBufferData != NULL) &&
        (ulBytesToWrite != 0U)  &&
        (pubDataToWrite != NULL))
    {
        /* Split data to be written to buffer into two sections, Post and PostWrap,
          to cover the possibility of writing a block of data to the end of the usable
          buffer region where it does not fit in the usable region. ulPostLen will be
          the size that can be fitted in to the end of the usable region, and ulPostWrapLen
          being that which goes beyond usable section and needs to be written to the start
          of the usable buffer region. */

          /*
          ===================================================================================
          =                                                           =                     =
          ===================================================================================
          |                                               |            |
          pStart                                          pPoke        pEnd


                                                          ========================
                                                          =                      =
                                                          ========================
                                                          |
                                                          pDataToWrite

                                                          |            |
                                                          pPost        pPostWrap

                                                          =============
                                                          =           =
                                                          =============
                                                                       ===========
                                                                       =         =
                                                                       ===========
                                                          written to
                                                          pPoke
                                                                       written to
                                                                       pStart
          */

        /* Check if there is enough free space in the buffer to write this chunk. */
        if (ulBytesToWrite < ptBufferData->ulBufferBytesFree)
        {
            /* Point to current poke pointer. */
            pubPost = &ptBufferData->pubBufferStartPtr[ptBufferData->ulWriteOffset];

            /* ulPostLen is the minimum of either the room left in the buffer (ulBufferBytesFree - ulAlreadyPoked)
            since the last write update, or the room between the current poke ptr and the end of the usable region. */

            if(   ptBufferData->ulBufferBytesFree < (ptBufferData->ulUsableBufferSize - ptBufferData->ulWriteOffset))
            {
                ulPostLen = ptBufferData->ulBufferBytesFree;
            }
            else
            {
                ulPostLen = ptBufferData->ulUsableBufferSize - ptBufferData->ulWriteOffset;
            }

            /* Point wrap pointer to start of usable buffer. */
            pubPostWrap = ptBufferData->pubBufferStartPtr;

            /* Calculate length of remaining bytes that need to be wrapped and written to start of buffer. */
            ulPostWrapLen = ulBytesToWrite - ulPostLen;

            /* If data cant fit before the end of the buffer, wrap it. */
            if (ulBytesToWrite >= ulPostLen)
            {
                /* If have some non-wrap data copy it to buffer. */
                if (ulPostLen)
                {
                    (void)CAPTRANS_MEMCPY(pubPost, pubDataToWrite, (size_t)ulPostLen);

                    /* If have some wrap data also copy it to buffer. */
                    if (ulPostWrapLen)
                    {
                        (void)CAPTRANS_MEMCPY(pubPostWrap, &pubDataToWrite[ulPostLen], (size_t)ulPostWrapLen);
                    }
                }
            }
            else
            {
                (void)CAPTRANS_MEMCPY(pubPost, pubDataToWrite, (size_t)ulBytesToWrite);
            }

            ptBufferData->ulWriteOffset += ulBytesToWrite;

            if (ptBufferData->ulWriteOffset >= ptBufferData->ulUsableBufferSize)
            {
                /* Wrap ptr back to start of usable buffer region. */
                ptBufferData->ulWriteOffset -= ptBufferData->ulUsableBufferSize;
            }

            /* Update the write pointer and poked data counts. */
            ptBufferData->ulBufferBytesFree -= ulBytesToWrite;
            ptBufferData->ulBufferBytesUsed += ulBytesToWrite;
        }
        else
        {
            /* No free space. */
            status = CAPTRANS_STATUS_NOT_OK;
        }
    }
    else
    {
        /* Invalid data. */
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }

    return status;
}

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_UTILS_BufferGetNumberOfBytesUsed
*/
uint32_t CAPTRANS_UTILS_BufferGetNumberOfBytesUsed(const CAPTRANS_UTILS_Buffer* ptBufferData)
{
    return ptBufferData->ulBufferBytesUsed;
}

/*--------------------------------------------------------------------------
Function Name: CAPTRANS_UTILS_BufferGetNumberOfBytesFree
*/
uint32_t CAPTRANS_UTILS_BufferGetNumberOfBytesFree(const CAPTRANS_UTILS_Buffer* ptBufferData)
{
    return ptBufferData->ulBufferBytesFree;
}

void CAPTRANS_UTILS_ChunkListInit(CAPTRANS_UTILS_ChunkList* chunk_list, uint32_t chunk_max_size, MEMMAN_API_MemoryPoolHandle *chunk_pool)
{
    chunk_list->previous = chunk_list;
    chunk_list->next = chunk_list;
    chunk_list->chunk_max_size = chunk_max_size;
    chunk_list->chunk_data = NULL;
    chunk_list->chunk_length = 0U;
    chunk_list->chunk_pool = chunk_pool;
    chunk_list->read_pos = 0U;
}

void CAPTRANS_UTILS_ChunkListFreeChunks(CAPTRANS_UTILS_ChunkList* chunk_list)
{
    CAPTRANS_UTILS_ChunkList* current_chunk;

    while(chunk_list->next != chunk_list)
    {
        current_chunk = chunk_list->next;
        chunk_list->next = chunk_list->next->next;

        (void)CAPTRANS_FREE_POOL(current_chunk->chunk_pool,current_chunk->chunk_data);
        (void)CAPTRANS_FREE_POOL(current_chunk->chunk_pool,current_chunk);
    }
    /* Re-Init */
    chunk_list->previous = chunk_list;
    chunk_list->next = chunk_list;
    chunk_list->chunk_length = 0U;
}

SYSTEM_STATUS CAPTRANS_UTILS_ChunkListWriteBytes(CAPTRANS_UTILS_ChunkList* chunk_list, const uint8_t* data, uint32_t data_len)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_UTILS_ChunkList* current_chunk;
    uint32_t buf_rem;

    current_chunk = chunk_list->previous;
    while((data_len > 0U) && (status == CAPTRANS_STATUS_OK))
    {
        /* Empty buf */
        if((current_chunk == chunk_list) || (current_chunk->chunk_length == current_chunk->chunk_max_size))
        {
            current_chunk = (CAPTRANS_UTILS_ChunkList*)CAPTRANS_ALLOC_POOL(current_chunk->chunk_pool,
                                                                           sizeof(CAPTRANS_UTILS_ChunkList));
            if(current_chunk == NULL)
            {
                status = CAPTRANS_STATUS_OUT_OF_MEMORY;
            }
            else
            {
                current_chunk->chunk_max_size = chunk_list->chunk_max_size;
                current_chunk->chunk_pool = chunk_list->chunk_pool;
                current_chunk->chunk_data = (uint8_t*)CAPTRANS_ALLOC_POOL(current_chunk->chunk_pool,
                                                                          current_chunk->chunk_max_size);
                if(current_chunk->chunk_data == NULL)
                {
                    (void)CAPTRANS_FREE_POOL(current_chunk->chunk_pool,current_chunk);
                    status = CAPTRANS_STATUS_OUT_OF_MEMORY;
                }
                else
                {
                    current_chunk->previous = chunk_list->previous;
                    current_chunk->next = chunk_list;
                    current_chunk->chunk_length = 0U;
                    chunk_list->previous->next = current_chunk;
                    chunk_list->previous = current_chunk;
                }
            }
        }
        else
        {
            buf_rem = (current_chunk->chunk_max_size - current_chunk->chunk_length);
            if(data_len <= buf_rem)
            {
                CAPTRANS_MEMCPY((void*)&current_chunk->chunk_data[current_chunk->chunk_length], (const void*)data, (size_t)data_len);
                current_chunk->chunk_length += data_len;
                chunk_list->chunk_length += data_len;
                data_len = 0U;
            }
            else
            {
                CAPTRANS_MEMCPY((void*)&current_chunk->chunk_data[current_chunk->chunk_length], (const void*)data, (size_t)buf_rem);
                current_chunk->chunk_length += buf_rem;
                chunk_list->chunk_length += buf_rem;
                data += buf_rem;
                data_len -= buf_rem;
            }
        }
    }

    return status;
}

void CAPTRANS_UTILS_ChunkListAppend(CAPTRANS_UTILS_ChunkList* chunk_list_a, CAPTRANS_UTILS_ChunkList* chunk_list_b)
{
    if(chunk_list_b->next != chunk_list_b)
    {
        chunk_list_a->previous->next = chunk_list_b->next;
        chunk_list_b->next->previous = chunk_list_a->previous;
        chunk_list_a->previous = chunk_list_b->previous;
        chunk_list_b->previous->next = chunk_list_a;
        chunk_list_a->chunk_length += chunk_list_b->chunk_length;

        chunk_list_b->previous = chunk_list_b;
        chunk_list_b->next = chunk_list_b;
        chunk_list_b->chunk_length = 0U;
    }
}

static const uint8_t rfc4648_base64_map[65] = {
    (uint8_t)'A', (uint8_t)'B', (uint8_t)'C', (uint8_t)'D', (uint8_t)'E', (uint8_t)'F', (uint8_t)'G', (uint8_t)'H',
    (uint8_t)'I', (uint8_t)'J', (uint8_t)'K', (uint8_t)'L', (uint8_t)'M', (uint8_t)'N', (uint8_t)'O', (uint8_t)'P',
    (uint8_t)'Q', (uint8_t)'R', (uint8_t)'S', (uint8_t)'T', (uint8_t)'U', (uint8_t)'V', (uint8_t)'W', (uint8_t)'X',
    (uint8_t)'Y', (uint8_t)'Z', (uint8_t)'a', (uint8_t)'b', (uint8_t)'c', (uint8_t)'d', (uint8_t)'e', (uint8_t)'f',
    (uint8_t)'g', (uint8_t)'h', (uint8_t)'i', (uint8_t)'j', (uint8_t)'k', (uint8_t)'l', (uint8_t)'m', (uint8_t)'n',
    (uint8_t)'o', (uint8_t)'p', (uint8_t)'q', (uint8_t)'r', (uint8_t)'s', (uint8_t)'t', (uint8_t)'u', (uint8_t)'v',
    (uint8_t)'w', (uint8_t)'x', (uint8_t)'y', (uint8_t)'z', (uint8_t)'0', (uint8_t)'1', (uint8_t)'2', (uint8_t)'3',
    (uint8_t)'4', (uint8_t)'5', (uint8_t)'6', (uint8_t)'7', (uint8_t)'8', (uint8_t)'9', (uint8_t)'+', (uint8_t)'/',
    (uint8_t)'='
};

void CAPTRANS_UTILS_InitBase64(CAPTRANS_UTILS_ChunkListBase64Context *base64Ctx)
{
    base64Ctx->base64Buf_pos = 0U;
}

SYSTEM_STATUS CAPTRANS_UTILS_ChunkListWriteBase64(CAPTRANS_UTILS_ChunkList* chunk_list, const uint8_t *data, uint32_t data_len, CAPTRANS_UTILS_ChunkListBase64Context *base64Ctx)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    uint8_t byte_pos = (uint8_t)(uint16_t)(base64Ctx->base64Buf_pos >> 3U);
    uint8_t bit_pos = (uint8_t)(base64Ctx->base64Buf_pos & 0x7U);
    uint32_t read_pos;

    for(read_pos = 0U; read_pos < data_len; read_pos++)
    {
        base64Ctx->base64Buf[byte_pos] = rfc4648_base64_map[((uint8_t)(base64Ctx->base64Buf[byte_pos] << (6U - bit_pos)) | (uint8_t)(data[read_pos] >> (2U + bit_pos))) & 0x3FU];
        byte_pos++;
        if(byte_pos == 76U)
        {
            base64Ctx->base64Buf[byte_pos++] = (uint8_t)'\r';
            base64Ctx->base64Buf[byte_pos++] = (uint8_t)'\n';
            status |= CAPTRANS_UTILS_ChunkListWriteBytes(chunk_list, (const uint8_t*)base64Ctx->base64Buf, (uint32_t)byte_pos);
            byte_pos = 0U;
        }
        base64Ctx->base64Buf[byte_pos] = data[read_pos] & (uint8_t)(0x3FU >> (4U - bit_pos));
        bit_pos = (bit_pos + 8U) % 6U;
        if(bit_pos == 0U)
        {
            base64Ctx->base64Buf[byte_pos] = rfc4648_base64_map[base64Ctx->base64Buf[byte_pos] & 0x3FU];
            byte_pos++;
        }
        if(byte_pos == 76U)
        {
            base64Ctx->base64Buf[byte_pos++] = (uint8_t)'\r';
            base64Ctx->base64Buf[byte_pos++] = (uint8_t)'\n';
            status |= CAPTRANS_UTILS_ChunkListWriteBytes(chunk_list, (const uint8_t*)base64Ctx->base64Buf, (uint32_t)byte_pos);
            byte_pos = 0U;
        }
    }

    base64Ctx->base64Buf_pos = (uint16_t)((uint16_t)byte_pos << 3U) | bit_pos;

    return status;
}

SYSTEM_STATUS CAPTRANS_UTILS_FlushBase64(CAPTRANS_UTILS_ChunkList* chunk_list, CAPTRANS_UTILS_ChunkListBase64Context *base64Ctx)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    uint8_t byte_pos = (uint8_t)(uint16_t)(base64Ctx->base64Buf_pos >> 3U);
    uint8_t bit_pos = (uint8_t)(base64Ctx->base64Buf_pos & 0x7U);

    if(bit_pos != 0U)
    {
        base64Ctx->base64Buf[byte_pos] = rfc4648_base64_map[(uint8_t)(base64Ctx->base64Buf[byte_pos] << (6U - bit_pos)) & 0x3FU];
        byte_pos++;
        if(byte_pos == 76U)
        {
            base64Ctx->base64Buf[byte_pos++] = (uint8_t)'\r';
            base64Ctx->base64Buf[byte_pos++] = (uint8_t)'\n';
            status |= CAPTRANS_UTILS_ChunkListWriteBytes(chunk_list, (const uint8_t*)base64Ctx->base64Buf, (uint32_t)byte_pos);
            byte_pos = 0U;
        }
    }
    switch(byte_pos % 4U)
    {
        case 0U:
            break;
        case 1U:
            /* Shouldn't happen */
            break;
        case 2U:
            base64Ctx->base64Buf[byte_pos++] = rfc4648_base64_map[64];
            if(byte_pos == 76U)
            {
                base64Ctx->base64Buf[byte_pos++] = (uint8_t)'\r';
                base64Ctx->base64Buf[byte_pos++] = (uint8_t)'\n';
                status |= CAPTRANS_UTILS_ChunkListWriteBytes(chunk_list, (const uint8_t*)base64Ctx->base64Buf, (uint32_t)byte_pos);
                byte_pos = 0U;
            }
            base64Ctx->base64Buf[byte_pos++] = rfc4648_base64_map[64];
            break;
        case 3U:
            base64Ctx->base64Buf[byte_pos++] = rfc4648_base64_map[64];
            break;
        default:
            break;
    }
    if(byte_pos != 0U)
    {
        base64Ctx->base64Buf[byte_pos++] = (uint8_t)'\r';
        base64Ctx->base64Buf[byte_pos++] = (uint8_t)'\n';
        status |= CAPTRANS_UTILS_ChunkListWriteBytes(chunk_list, (const uint8_t*)base64Ctx->base64Buf, (uint32_t)byte_pos);
    }
    base64Ctx->base64Buf_pos = 0U;
    return status;
}

void CAPTRANS_UTILS_FreeChunk(CAPTRANS_UTILS_ChunkList* chunk_list, CAPTRANS_UTILS_ChunkList* chunk)
{
    CAPTRANS_UTILS_ChunkList* prev_chunk = chunk->previous;
    CAPTRANS_UTILS_ChunkList* next_chunk = chunk->next;

    /* unlink chunk */
    prev_chunk->next = next_chunk;
    next_chunk->previous= prev_chunk;

    /* update chunk_list length*/
    chunk_list->chunk_length -= chunk->chunk_length;

    if(chunk->chunk_data)
    {
        (void)CAPTRANS_FREE_POOL(chunk->chunk_pool, chunk->chunk_data);
        (void)CAPTRANS_FREE_POOL(chunk->chunk_pool, chunk);
    }
}

SYSTEM_STATUS CAPTRANS_UTILS_ReadLine(CAPTRANS_UTILS_ChunkList* chunk_list, const uint8_t** data, uint32_t* data_length)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_UTILS_ChunkList* current_chunk;
    uint8_t * line;
    uint32_t line_length = 0U;
    uint32_t line_pos = 0U;
    uint32_t current_pos;

    *data = NULL;

    current_pos = chunk_list->read_pos;

    current_chunk = chunk_list;
    while(current_chunk->next != chunk_list)
    {
        current_chunk = current_chunk->next;
        while(current_pos < current_chunk->chunk_length)
        {
            if( (current_chunk->chunk_data[current_pos] == (uint8_t)'\r') ||
                (current_chunk->chunk_data[current_pos] == (uint8_t)'\n'))
            {
                status = CAPTRANS_STATUS_OK;
                break;
            }
            line_length++;
            current_pos++;
        }
        if(status == CAPTRANS_STATUS_OK)
        {
            break;
        }
        current_pos = 0U;
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        line = CAPTRANS_ALLOC(line_length+1U);
        if(line == NULL)
        {
            status = CAPTRANS_STATUS_OUT_OF_MEMORY;
        }
        else
        {
            current_chunk = chunk_list->next;
            current_pos = chunk_list->read_pos;

            while(line_pos < line_length)
            {
                if((line_length - line_pos) < (current_chunk->chunk_length - current_pos))
                {
                    CAPTRANS_MEMCPY(&line[line_pos], &current_chunk->chunk_data[current_pos], (size_t)line_length - (size_t)line_pos);
                    line_pos = line_length;
                    break;
                }
                else
                {
                    CAPTRANS_MEMCPY(&line[line_pos], &current_chunk->chunk_data[current_pos], (size_t)current_chunk->chunk_length - (size_t)current_pos);
                    line_pos += (current_chunk->chunk_length - current_pos);

                    /* we have read this chunk now so free it */
                    CAPTRANS_UTILS_FreeChunk(chunk_list, current_chunk);

                    /* Start at beginning again */
                    current_chunk = chunk_list->next;
                    current_pos = 0U;
                }
            }
            chunk_list->read_pos = current_pos+line_length;

            line[line_length] = 0U;
            *data = line;
            *data_length = line_length;

            if(current_chunk->chunk_data[chunk_list->read_pos] == (uint8_t)'\r')
            {
                /* eat \r */
                chunk_list->read_pos++;
                if(current_chunk->chunk_data[chunk_list->read_pos] == (uint8_t)'\n')
                {
                    /* eat \n */
                    chunk_list->read_pos++;
                }
            }
            else if(current_chunk->chunk_data[chunk_list->read_pos] == (uint8_t)'\n')
            {
                /* eat \r */
                chunk_list->read_pos++;
                if(current_chunk->chunk_data[chunk_list->read_pos] == (uint8_t)'\r')
                {
                    /* eat \n */
                    chunk_list->read_pos++;
                }
            }
            else
            {
                /* line doesn't end in \n or \r */
            }
        }
    }
    return status;
}

void CAPTRANS_UTILS_FreeLine(const CAPTRANS_UTILS_ChunkList* chunk_list, const uint8_t* data)
{
    (void)CAPTRANS_FREE_POOL(chunk_list->chunk_pool, (void*)data);
}

SYSTEM_STATUS CAPTRANS_UTILS_PNGEncodeBase64(CAPTRANS_UTILS_ChunkList* chunkList, const uint8_t* bmpdata, const CAPTRANS_UTILS_ClutEntry* bmpclut, uint16_t clut_count, uint16_t w, uint16_t h)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_UTILS_ChunkListBase64Context base64Ctx;
    uint8_t *filtered_data;
    uint8_t *chunk;
    uint32_t chunk_size;

    const uint8_t png_hdr[8] = {0x89U, (uint8_t)'P', (uint8_t)'N', (uint8_t)'G', 0x0DU, 0x0AU, 0x1AU, 0x0AU};
    uint16_t colour;
    uint32_t row;
    uint32_t pos;
    uint32_t length;
    uint32_t CRC;
    uint32_t offset;
    z_stream stream;
    int err;
    uint32_t last_total_out;

    DIAG_DECLARE_FUNCTION("CAPTRANS_UTILS_PNGEncodeBase64");
    DIAG_LOG_FN_ENTRY(CAPTRANS_LogID);

    CAPTRANS_UTILS_InitBase64(&base64Ctx);

    filtered_data = (uint8_t*)CAPTRANS_ALLOC((uint32_t)w+1U);
    if(filtered_data == NULL)
    {
        DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to allocate filter buffer"));
        status = CAPTRANS_STATUS_OUT_OF_MEMORY;
    }
    else
    {
        stream.next_out = NULL;
        stream.avail_out = 0U;
        stream.zalloc = (alloc_func)0;
        stream.zfree = (free_func)0;
        stream.opaque = (voidpf)0;
        last_total_out = 0U;
        /*lint -save -e960 */
        err = deflateInit2(&stream, Z_BEST_SPEED, Z_DEFLATED, MAX_WBITS, DEF_MEM_LEVEL, Z_DEFAULT_STRATEGY/*Z_RLE*/);
        /*lint -restore  */

        if (err != Z_OK)
        {
            DIAG_LOG_ERROR(CAPTRANS_LogID, ("failed deflateInit2 err=%d", err));
            status = CAPTRANS_STATUS_NOT_OK;
        }
        else
        {
            /* Increasing the chunk size from 0x100 to 0x400 i.e, from 256 bytes to 1k bytes to accomodate more data into buffer.
               CDETS: CSCvd17433: Deflate was failing in few cases as the buffer size was just adequate to fill the data
               but was falling short of very few bytes for the trailer. Hence increasing the size to a large value to
               accomodate large data. */
            chunk_size = (uint32_t)deflateBound(&stream, ((uLong)w+1U)) + 0x400U;

            /* check against IHDR */
            if(chunk_size < 25U)
            {
                chunk_size = 25U;
            }
            /* check against PLTE (Note tRNS always less then PLTE) */
            if(chunk_size < (12U+((uint32_t)clut_count*3U)))
            {
                chunk_size = (12U+((uint32_t)clut_count*3U));
            }

            chunk = (uint8_t*)CAPTRANS_ALLOC(chunk_size);
            if(chunk == NULL)
            {
                DIAG_LOG_ERROR(CAPTRANS_LogID, ("Failed to allocate zlib out buffer"));
                status |= CAPTRANS_STATUS_OUT_OF_MEMORY;
            }
            else
            {
                status |= CAPTRANS_UTILS_ChunkListWriteBase64(chunkList, png_hdr, sizeof(png_hdr), &base64Ctx);

                /* IHDR */
                pos = 0U;
                chunk[pos++] = 0U;
                chunk[pos++] = 0U;
                chunk[pos++] = 0U;
                chunk[pos++] = 0U;
                chunk[pos++] = (uint8_t)'I';
                chunk[pos++] = (uint8_t)'H';
                chunk[pos++] = (uint8_t)'D';
                chunk[pos++] = (uint8_t)'R';
                chunk[pos++] = 0x00U;
                chunk[pos++] = 0x00U;
                chunk[pos++] = (uint8_t)(w >> 8U) & 0xFFU;
                chunk[pos++] = (uint8_t)w & 0xFFU;
                chunk[pos++] = 0x00U;
                chunk[pos++] = 0x00U;
                chunk[pos++] = (uint8_t)(h >> 8U) & 0xFFU;
                chunk[pos++] = (uint8_t)h & 0xFFU;
                chunk[pos++] = 8U; /* bit depth */
                chunk[pos++] = 3U; /* Colour type */
                chunk[pos++] = 0U; /* Compression method */
                chunk[pos++] = 0U; /* Filter method */
                chunk[pos++] = 0U; /* Interlace mode */

                length = (pos - 8U);

                offset = 0U;

                chunk[offset++] = (uint8_t)((length >> 24U) & 0xFFU);
                chunk[offset++] = (uint8_t)((length >> 16U) & 0xFFU);
                chunk[offset++] = (uint8_t)((length >> 8U) & 0xFFU);
                chunk[offset++] = (uint8_t)(length & 0xFFU);

                CRC = 0U;
                (void)SYSTEMUTIL_TBX_ALGO_ComputeCRC32(g_captrans_utils_ctx,
                                                                  SYSTEMUTIL_TBX_CRC32_ALGO_REVERSED,
                                                                  &chunk[offset],
                                                                  (pos - offset),
                                                                  &CRC);
                chunk[pos++] = (uint8_t)((CRC >> 24U) & 0xFFU);
                chunk[pos++] = (uint8_t)((CRC >> 16U) & 0xFFU);
                chunk[pos++] = (uint8_t)((CRC >> 8U) & 0xFFU);
                chunk[pos++] = (uint8_t)(CRC & 0xFFU);

                status |= CAPTRANS_UTILS_ChunkListWriteBase64(chunkList, chunk, pos, &base64Ctx);

                /* PLTE */
                pos = 0U;
                chunk[pos++] = 0U;
                chunk[pos++] = 0U;
                chunk[pos++] = 0U;
                chunk[pos++] = 0U;
                chunk[pos++] = (uint8_t)'P';
                chunk[pos++] = (uint8_t)'L';
                chunk[pos++] = (uint8_t)'T';
                chunk[pos++] = (uint8_t)'E';
                for(colour = 0U; colour < clut_count; colour++)
                {
                    chunk[pos++] = bmpclut[colour][0] & 0xFFU;
                    chunk[pos++] = bmpclut[colour][1] & 0xFFU;
                    chunk[pos++] = bmpclut[colour][2] & 0xFFU;
                }

                length = (pos - 8U);

                offset = 0U;

                chunk[offset++] = (uint8_t)((length >> 24U) & 0xFFU);
                chunk[offset++] = (uint8_t)((length >> 16U) & 0xFFU);
                chunk[offset++] = (uint8_t)((length >> 8U) & 0xFFU);
                chunk[offset++] = (uint8_t)(length & 0xFFU);

                CRC = 0U;
                (void)SYSTEMUTIL_TBX_ALGO_ComputeCRC32(g_captrans_utils_ctx,
                                                                  SYSTEMUTIL_TBX_CRC32_ALGO_REVERSED,
                                                                  &chunk[offset],
                                                                  (pos - offset),
                                                                  &CRC);
                chunk[pos++] = (uint8_t)((CRC >> 24U) & 0xFFU);
                chunk[pos++] = (uint8_t)((CRC >> 16U) & 0xFFU);
                chunk[pos++] = (uint8_t)((CRC >> 8U) & 0xFFU);
                chunk[pos++] = (uint8_t)(CRC & 0xFFU);

                status |= CAPTRANS_UTILS_ChunkListWriteBase64(chunkList, chunk, pos, &base64Ctx);

                /* tRNS */
                pos = 0U;
                chunk[pos++] = 0U;
                chunk[pos++] = 0U;
                chunk[pos++] = 0U;
                chunk[pos++] = 0U;
                chunk[pos++] = (uint8_t)'t';
                chunk[pos++] = (uint8_t)'R';
                chunk[pos++] = (uint8_t)'N';
                chunk[pos++] = (uint8_t)'S';
                for(colour = 0U; colour < clut_count; colour++)
                {
                    chunk[pos++] = bmpclut[colour][3] & 0xFFU;
                }

                length = (pos - 8U);

                offset = 0U;

                chunk[offset++] = (uint8_t)((length >> 24U) & 0xFFU);
                chunk[offset++] = (uint8_t)((length >> 16U) & 0xFFU);
                chunk[offset++] = (uint8_t)((length >> 8U) & 0xFFU);
                chunk[offset++] = (uint8_t)(length & 0xFFU);

                CRC = 0U;
                (void)SYSTEMUTIL_TBX_ALGO_ComputeCRC32(g_captrans_utils_ctx,
                                                                  SYSTEMUTIL_TBX_CRC32_ALGO_REVERSED,
                                                                  &chunk[offset],
                                                                  (pos - offset),
                                                                  &CRC);
                chunk[pos++] = (uint8_t)((CRC >> 24U) & 0xFFU);
                chunk[pos++] = (uint8_t)((CRC >> 16U) & 0xFFU);
                chunk[pos++] = (uint8_t)((CRC >> 8U) & 0xFFU);
                chunk[pos++] = (uint8_t)(CRC & 0xFFU);

                status |= CAPTRANS_UTILS_ChunkListWriteBase64(chunkList, chunk, pos, &base64Ctx);

                /* IDAT */
                pos = 0U;
                chunk[pos++] = 0U;
                chunk[pos++] = 0U;
                chunk[pos++] = 0U;
                chunk[pos++] = 0U;
                chunk[pos++] = (uint8_t)'I';
                chunk[pos++] = (uint8_t)'D';
                chunk[pos++] = (uint8_t)'A';
                chunk[pos++] = (uint8_t)'T';

                stream.next_out = &chunk[pos];
                stream.avail_out = (uInt)(chunk_size - (pos + 4U));

                for(row = 0U; row < h; row++)
                {
                    uint32_t filter_byte;
                    uint8_t last_byte  = 0U;
                    uint8_t* pRow = (uint8_t*)(&bmpdata[row*w]);

                    filtered_data[0] = 1U;
                    for(filter_byte = 0U; filter_byte < w ; filter_byte++)
                    {
                        filtered_data[filter_byte + 1U] = pRow[filter_byte ] - last_byte ;
                         last_byte = pRow[filter_byte ];
                    }

                    stream.next_in = (Bytef*)filtered_data;
                    stream.avail_in = (uInt)w + 1U;

                    while(status == CAPTRANS_STATUS_OK)
                    {
                        err = deflate(&stream, Z_SYNC_FLUSH);
                        if (err != Z_OK)
                        {
                            DIAG_LOG_ERROR(CAPTRANS_LogID, ("failed deflate err=%d",err));
                            (void)deflateEnd(&stream);
                            status |= CAPTRANS_STATUS_NOT_OK;
                        }
                        else
                        {
                            if(stream.avail_out == 0U)
                            {
                                length = stream.total_out - last_total_out;
                                last_total_out = stream.total_out;
                                pos += length;

                                offset = 0U;

                                chunk[offset++] = (uint8_t)((length >> 24U) & 0xFFU);
                                chunk[offset++] = (uint8_t)((length >> 16U) & 0xFFU);
                                chunk[offset++] = (uint8_t)((length >> 8U) & 0xFFU);
                                chunk[offset++] = (uint8_t)(length & 0xFFU);

                                CRC = 0U;
                                (void)SYSTEMUTIL_TBX_ALGO_ComputeCRC32(g_captrans_utils_ctx,
                                                                                  SYSTEMUTIL_TBX_CRC32_ALGO_REVERSED,
                                                                                  &chunk[offset],
                                                                                  (pos - offset),
                                                                                  &CRC);
                                chunk[pos++] = (uint8_t)((CRC >> 24U) & 0xFFU);
                                chunk[pos++] = (uint8_t)((CRC >> 16U) & 0xFFU);
                                chunk[pos++] = (uint8_t)((CRC >> 8U) & 0xFFU);
                                chunk[pos++] = (uint8_t)(CRC & 0xFFU);

                                status |= CAPTRANS_UTILS_ChunkListWriteBase64(chunkList, chunk, pos, &base64Ctx);

                                pos = 8U;

                                stream.next_out = &chunk[pos];
                                stream.avail_out = (uInt)(chunk_size - (pos + 4U));
                            }
                            else
                            {
                                break;
                            }
                        }
                    }

                }
                err = deflate(&stream, Z_FINISH);

                if (err != Z_STREAM_END)
                {
                    DIAG_LOG_ERROR(CAPTRANS_LogID, (" failed deflate err=%d",err));
                    (void)deflateEnd(&stream);
                    status |= CAPTRANS_STATUS_NOT_OK;
                }
                else
                {
                    length = stream.total_out - last_total_out;
                    if(length > 0U)
                    {
                        last_total_out = stream.total_out;
                        pos += length;

                        offset = 0U;

                        chunk[offset++] = (uint8_t)((length >> 24U) & 0xFFU);
                        chunk[offset++] = (uint8_t)((length >> 16U) & 0xFFU);
                        chunk[offset++] = (uint8_t)((length >> 8U) & 0xFFU);
                        chunk[offset++] = (uint8_t)(length & 0xFFU);

                        CRC = 0U;
                        (void)SYSTEMUTIL_TBX_ALGO_ComputeCRC32(g_captrans_utils_ctx,
                                                                          SYSTEMUTIL_TBX_CRC32_ALGO_REVERSED,
                                                                          &chunk[offset],
                                                                          (pos - offset),
                                                                          &CRC);
                        chunk[pos++] = (uint8_t)((CRC >> 24U) & 0xFFU);
                        chunk[pos++] = (uint8_t)((CRC >> 16U) & 0xFFU);
                        chunk[pos++] = (uint8_t)((CRC >> 8U) & 0xFFU);
                        chunk[pos++] = (uint8_t)(CRC & 0xFFU);

                        status |= CAPTRANS_UTILS_ChunkListWriteBase64(chunkList, chunk, pos, &base64Ctx);
                    }
                }
                err = deflateEnd(&stream);

                /* IEND */
                pos = 0U;
                chunk[pos++] = 0U;
                chunk[pos++] = 0U;
                chunk[pos++] = 0U;
                chunk[pos++] = 0U;
                chunk[pos++] = (uint8_t)'I';
                chunk[pos++] = (uint8_t)'E';
                chunk[pos++] = (uint8_t)'N';
                chunk[pos++] = (uint8_t)'D';

                length = (pos - 8U);

                offset = 0U;

                chunk[offset++] = (uint8_t)((length >> 24U) & 0xFFU);
                chunk[offset++] = (uint8_t)((length >> 16U) & 0xFFU);
                chunk[offset++] = (uint8_t)((length >> 8U) & 0xFFU);
                chunk[offset++] = (uint8_t)(length & 0xFFU);

                CRC = 0U;
                (void)SYSTEMUTIL_TBX_ALGO_ComputeCRC32(g_captrans_utils_ctx,
                                                                  SYSTEMUTIL_TBX_CRC32_ALGO_REVERSED,
                                                                  &chunk[offset],
                                                                  (pos - offset),
                                                                  &CRC);
                chunk[pos++] = (uint8_t)((CRC >> 24U) & 0xFFU);
                chunk[pos++] = (uint8_t)((CRC >> 16U) & 0xFFU);
                chunk[pos++] = (uint8_t)((CRC >> 8U) & 0xFFU);
                chunk[pos++] = (uint8_t)(CRC & 0xFFU);

                status |= CAPTRANS_UTILS_ChunkListWriteBase64(chunkList, chunk, pos, &base64Ctx);
                status |= CAPTRANS_UTILS_FlushBase64(chunkList, &base64Ctx);

            }
            (void)CAPTRANS_FREE(chunk);
        }
        (void)CAPTRANS_FREE(filtered_data);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_LogID, status);
    return status;
}

/*===========================================================================*/
/**  @brief A utility to convert of PTS or STC value in ClockValue form to a
  *  32 bit unsigned integer.
  *
  *  @param[in]  val - a PTS or STC value in ClockValue form.
  *
  *  @return The value represented in milliseconds.
  */
/*===========================================================================*/
uint32_t CAPTRANS_UTILS_ConvertPtsToMilliSeconds(ClockValue val)
{
    uint32_t millis;

    /* There are 90 PTS ticks per millisecond. This function works by first
    doing a right shift on the ClockValue, thereby allowing it to fit into
    a uint32_t, and then dividing the result by 45 to give a total division
    factor of 90. */

    millis = (val.low >> 1U) & 0x7FFFFFFFU; /* ensures that bit 31 = 0 as bits introduced by right shifted are undefined */
    millis |= (val.high << 31U); /* Ensure that bit 31 is set if val.high LSB is set */

    millis /= 45U;

    return millis;
}

/*===========================================================================*/
/**  @brief A utility to validate ClockValues then calculate the difference in
  *  milliseconds between a PTS value and an STC value. The result is an integer
  *  which is positive if the PTS is greater than the STC.
  *
  *  @param[in]  pts - ClockValue structure containing the PTS.
  *  @param[in]  stc - ClockValue structure containing the STC.
  *  @param[out] i_diff_ms - the difference in milliseconds.
  */
/*===========================================================================*/
int32_t CAPTRANS_UTILS_GetMilliSecondsUntilPts(ClockValue pts, ClockValue stc)
{
    uint32_t diff;
    uint32_t pts_milli;
    uint32_t stc_milli;
    int32_t diff_ms = 0;

    DIAG_DECLARE_FUNCTION("CAPTRANS_UTILS_GetMilliSecondsUntilPts");

    /* High part may only be 0 or 1 - raise an error if it isn't */
    if ((pts.high > 1U) || (stc.high > 1U))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("pts or stc out of range"));
    }
    else
    {
        pts_milli = CAPTRANS_UTILS_ConvertPtsToMilliSeconds(pts);
        stc_milli = CAPTRANS_UTILS_ConvertPtsToMilliSeconds(stc);

        if (pts_milli > stc_milli)
        {
            diff = pts_milli - stc_milli;
            if(diff > CAPTRANS_UTILS_HALF_MS_PTS_MAX)
            {
                diff_ms = (int32_t)diff - CAPTRANS_UTILS_MS_PTS_MAX;
            }
            else
            {
                diff_ms = (int32_t)diff;
            }
        }
        else
        {
            diff = stc_milli - pts_milli;
            if(diff > CAPTRANS_UTILS_HALF_MS_PTS_MAX)
            {
                diff_ms = CAPTRANS_UTILS_MS_PTS_MAX - (int32_t)diff;
            }
            else
            {
                diff_ms = (0 - (int32_t)diff);
            }
        }
    }
    return diff_ms;
}


/*===========================================================================*/
/**  @brief A utility to validate ClockValues then calculate the difference in
  *  milliseconds between an STC value and a PTS value. The result is an integer
  *  which is positive if the STC is greater than the PTS (ie. latency).
  *  This is direct inverse of CAPTRANS_UTILS_GetMilliSecondsUntilPts
  *
  *  @param[in]  pts - ClockValue structure containing the PTS.
  *  @param[in]  stc - ClockValue structure containing the STC.
  */
/*===========================================================================*/
int32_t CAPTRANS_UTILS_GetPtsMilliSecondsLatency(ClockValue pts, ClockValue stc)
{
    int32_t diff_ms = CAPTRANS_UTILS_GetMilliSecondsUntilPts(pts, stc);
    return -diff_ms;
}

/*===========================================================================*/
/**  @brief A utility to compare ClockValues within half ClockValue range.
  *  The result is an integer
  *     -1 if cv1 < cv2.
  *      0 if cv1 == cv2
  *      1 if cv1 > cv2.
  *
  *  @param[in]  cv1 - ClockValue structure containing the PTS.
  *  @param[in]  cv2 - ClockValue structure containing the STC.
  */
/*===========================================================================*/
int CAPTRANS_UTILS_ClockValueCmp(ClockValue cv1, ClockValue cv2)
{
    xuint64_t diff;
    xuint64_t xpts_max = u32_to_xuint64_t(2U,0U);
    xuint64_t xpts_half_max = u32_to_xuint64_t(1U,0U);
    xuint64_t xcv1 = u32_to_xuint64_t(cv1.high,cv1.low);
    xuint64_t xcv2 = u32_to_xuint64_t(cv2.high,cv2.low);
    int ret;

    /* diff = cv1 - cv2 */
    diff = xuint64_t_sub(&xcv1,&xcv2);

    /* make modulus xpts_max i.e. cv2 > cv1 */
    if(xuint64_t_cmp(&diff, &xpts_max) >= 0)
    {
        diff = xuint64_t_add(&diff,&xpts_max);
    }

    if(xuint64_t_cmp(&diff, &u64zero) == 0)
    {
        ret = 0;
    }
    else
    {
        if(xuint64_t_cmp(&diff, &xpts_half_max) <= 0)
        {
            ret = 1;
        }
        else
        {
            ret = -1;
        }
    }

    return ret;
}

/** @brief convert xint64_t number to string */
const char* xint64_t_to_string(const xint64_t* num, char* buffer, size_t buffer_length)
{
    bool negative = false;
    xint64_t abs_num;
    xint64_t tentopowersixteen;
    xint64_t tentopowereight;
    xint64_t temp;
    uint32_t high_nums;
    uint32_t mid_nums;
    uint32_t low_nums;

    if(buffer_length > 2U)
    {
        if(xint64_t_cmp(num, &i64zero) < 0)
        {
            negative = true;
            abs_num = xint64_t_sub(&i64zero, num);
            buffer[0] = '-';
            buffer++;
            buffer_length--;
        }
        else
        {
            abs_num = *num;
        }

        tentopowersixteen = i32_to_xint64_t(2328306,1874919424U);
        tentopowereight = i32_to_xint64_t(0,100000000U);

        temp = xint64_t_div(&abs_num, &tentopowersixteen);
        if(xint64_t_cmp(&temp, &i64zero) > 0)
        {
            high_nums = xint64_t_low(&temp);
            temp = xint64_t_mult(&temp, &tentopowersixteen);
            abs_num = xint64_t_sub(&abs_num, &temp);
        }
        else
        {
            high_nums = 0U;
        }

        temp = xint64_t_div(&abs_num, &tentopowereight);
        if(xint64_t_cmp(&temp, &i64zero) > 0)
        {
            mid_nums = xint64_t_low(&temp);
            temp = xint64_t_mult(&temp, &tentopowereight);
            abs_num = xint64_t_sub(&abs_num, &temp);
        }
        else
        {
            mid_nums = 0U;
        }

        low_nums = xint64_t_low(&abs_num);


        if(high_nums > 0U)
        {
            (void)snprintf(buffer, buffer_length, "%u%.8u%.8u", high_nums, mid_nums, low_nums);
        }
        else if(mid_nums > 0U)
        {
            (void)snprintf(buffer, buffer_length, "%u%.8u", mid_nums, low_nums);
        }
        else
        {
            (void)snprintf(buffer, buffer_length, "%u", low_nums);
        }
        if(negative)
        {
            buffer--;
        }
    }
    else
    {
        buffer = NULL;
    }
    return buffer;
}

/* EVO_PORT START */
/*===========================================================================*/
/**  @brief Add the job data into given list.
  *
  *  @param[in]  SYSTEMUTIL_DLIST_List_t list of job nodes.
  *  @param[in]  void *p_object_data     object data to be added.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_UTILS_AddDataInList(SYSTEMUTIL_DLIST_List_t list,
                                        void *p_object_data)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t node = NULL; /* Systemutil node is actaully a pointer. */
    DIAG_DECLARE_FUNCTION("CAPTRANS_UTILS_AddDataInList");

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_NodeCreate(&node,
                                                    g_captrans_utils_ctx,
                                                    p_object_data)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_DLIST_NodeCreate() failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Append(list, node)))
    {
        DIAG_LOG_WARN(CAPTRANS_LogID, ("SYSTEMUTIL_DLIST_Append() failed."));
    }
    else
    {
        status = CAPTRANS_STATUS_OK;
    }

    return status;
}

/*===========================================================================*/
/**  @brief Converts the string to integer.
  *
  *  @param[in]  char* string
  *  @param[out] int32_t* number
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_UTILS_Atoi(char* string,int32_t* number)
{
    SYSTEM_STATUS       status          = CAPTRANS_STATUS_NOT_OK;
    int32_t             negive_flag     = 1 ;
    uint32_t            count           = 0 ;

    if((string != NULL) && (number != NULL))
    {
        *number = 0;
        switch (string[0])
        {
            case '-':
                negive_flag = -1;
                break;
            case '+':
                negive_flag = 1;
                break;
        }

        for(count = 0; ((string[count] != '\0') && (string[count] == 0x08)); count++)
        {
            ;
        }

        if(string[count] == '-')
        {
            negive_flag = -1;
            count = count + 1;
        }

        for(; ((string[count] != '\0') && (string[count] != 0x08)); count++)
        {
            *number = 10 * (*number) + (string[count] - '0');
        }

        *number *= negive_flag;
        status = CAPTRANS_STATUS_OK;
    }
    return status;
}

/* EVO_PORT END */

#ifdef CAPTRANS_DEBUG_MEMORY

/** @link CAPTRANS_UTILS_memset() CAPTRANS_UTILS_memset() @endlink */
void * CAPTRANS_UTILS_memset(void * s, int c, size_t n)
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_UTILS_memset");
    DIAG_LOG_FATAL(CAPTRANS_LogID, ("s=%p, c=%d, n=%d, from=%p", s, c, n, __builtin_return_address(0)));
    return memset(s, c, n);
}

/** @link CAPTRANS_UTILS_memcpy() CAPTRANS_UTILS_memcpy() @endlink */
void * CAPTRANS_UTILS_memcpy(void *dest, void *src, size_t n)
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_UTILS_memcpy");
    DIAG_LOG_FATAL(CAPTRANS_LogID, ("dest=%p, src=%p, n=%d, from=%p", dest, src, n, __builtin_return_address(0)));
    return memcpy(dest, src, n);
}

/** @link CAPTRANS_UTILS_AllocStaticP() CAPTRANS_UTILS_AllocStaticP() @endlink */
void * CAPTRANS_UTILS_AllocStaticP(MEMMAN_API_MemoryPoolHandle * hdl, uint32_t size)
{
    void * ret = NULL;
    DIAG_DECLARE_FUNCTION("CAPTRANS_ALLOCStaticP");

    ret = malloc((size_t)size);
    DIAG_LOG_FATAL(CAPTRANS_LogID, ("ptr=%p, size=%u, from=%p", ret, size, __builtin_return_address(0)));
    return ret;
}

/** @link CAPTRANS_UTILS_FreeStaticP() CAPTRANS_UTILS_FreeStaticP() @endlink */
SYSTEM_STATUS CAPTRANS_UTILS_FreeStaticP(MEMMAN_API_MemoryPoolHandle * hdl, void *ptr)
{
    DIAG_DECLARE_FUNCTION("CAPTRANS_UTILS_FreeStaticP");
    free(ptr);
    DIAG_LOG_FATAL(CAPTRANS_LogID, ("ptr=%p, from=%p", ptr, __builtin_return_address(0)));
    return MEMMAN_API_STATUS_OK;
}

#endif
/*=========================================================================
End of File.
=========================================================================*/

