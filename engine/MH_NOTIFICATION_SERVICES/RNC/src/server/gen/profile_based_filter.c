/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*System include files*/
#include <sys/types.h>
#include <unistd.h>
#include <string.h>

/*Local include files*/
#include "rnc_mt.h"
#include "rnc_err.h"
#include "rnc_utils.h"
#include "profile_based_filter.h"
#include "ldai_tms.h"

#define BIT_PER_BYTE    8u
#define PROFILES_STORAGE_LEN (0xFFFFu/BIT_PER_BYTE)
static bool     g_is_inited = false;
static uint8_t  g_PreparationProfileFlags[LDAI_TMS_PROFILE_FLAG_ARRAY_SIZE];
static uint8_t  g_CurrentProfileFlags[LDAI_TMS_PROFILE_FLAG_ARRAY_SIZE];
static uint8_t  g_PreparationProfilesStorage[ PROFILES_STORAGE_LEN ];
static uint8_t  g_CurrentProfilesStorage[ PROFILES_STORAGE_LEN ];
static bool     g_is_enable_filter = false;
/**/
static void        rnc_pbf_ResetPreparationProfile(void);
static void        rnc_pbf_ResetCurrentProfile(void);

/* ========================================================= */
static void        rnc_pbf_ResetPreparationProfile(void)
{
    memset( g_PreparationProfileFlags, 0, LDAI_TMS_PROFILE_FLAG_ARRAY_SIZE );
    g_PreparationProfileFlags[ 0 ] = 0xFFu;
    g_PreparationProfileFlags[ 1 ] = 0xC0u;

    memset( g_PreparationProfilesStorage, 0, PROFILES_STORAGE_LEN );
}

static void        rnc_pbf_ResetCurrentProfile(void)
{
    memset( g_CurrentProfileFlags, 0, LDAI_TMS_PROFILE_FLAG_ARRAY_SIZE );

    memset( g_CurrentProfilesStorage, 0, PROFILES_STORAGE_LEN );
}

/* ========================================================= */
RNC_MSG_STAT RNC_PBF_Init(void)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_PBF_Init");

    if( false == g_is_inited )
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
        g_is_inited = true;
        rnc_pbf_ResetPreparationProfile();
        rnc_pbf_ResetCurrentProfile();
        g_is_enable_filter = false;
    }
    return status;
}

RNC_MSG_STAT RNC_PBF_Term(void)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_PBF_Term");

    if( true == g_is_inited )
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
        g_is_inited = false;
        rnc_pbf_ResetPreparationProfile();
        rnc_pbf_ResetCurrentProfile();
        g_is_enable_filter = false;
    }
    return status;
}

RNC_MSG_STAT RNC_PBF_ProfilesUpdate(uint16_t profile_id,
                                    uint8_t bit_offset_value,
                                    bool last_update_mark)
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;
    uint16_t        numByte;
    uint8_t         numBit;
    uint8_t         val;
    DIAG_DECLARE_FUNCTION("RNC_PBF_ProfilesUpdate");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start. ProfileID:%u[0x%04X] SET, bit:%u",
                                      profile_id, profile_id,
                                      bit_offset_value));
    E_SET(true==g_is_inited, status, RNC_MSG_STATUS_FAILURE);

    if( true == last_update_mark )
    {
        memcpy( g_CurrentProfileFlags, g_PreparationProfileFlags, LDAI_TMS_PROFILE_FLAG_ARRAY_SIZE );

        memcpy( g_CurrentProfilesStorage, g_PreparationProfilesStorage, PROFILES_STORAGE_LEN );
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Current ProfileFlags and ProfilesStorage updated"));
        rnc_pbf_ResetPreparationProfile();
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Before 0x%02X %02X %02X %02X %02X %02X %02X %02X",
                                            g_PreparationProfileFlags[ 0 ],
                                            g_PreparationProfileFlags[ 1 ],
                                            g_PreparationProfileFlags[ 2 ],
                                            g_PreparationProfileFlags[ 3 ],
                                            g_PreparationProfileFlags[ 4 ],
                                            g_PreparationProfileFlags[ 5 ],
                                            g_PreparationProfileFlags[ 6 ],
                                            g_PreparationProfileFlags[ 7 ]));

        /* g_PreparationProfileFlags */
        E_CND(bit_offset_value<54);
        /*
         * Array have length LDAI_TMS_PROFILE_FLAG_ARRAY_SIZE.
         * b[0] = 0xFF
         * b[1] = 0xC0 |(p00p01p02p03p04p05)
         * b[2] = (p06p07p08p09p10p11p12p13)
         * b[3] = (p14p15p16p17p18p19p20p21)
         * b[4] = (p22p23p24p25p26p27p28p29)
         * b[5] = (p30p31p32p33p34p35p36p37)
         * b[6] = (p38p39p40p41p42p43p44p45)
         * b[7] = (p46p47p48p49p50p51p52p53)
         */
        numByte = ( ( 10 + bit_offset_value ) / BIT_PER_BYTE );
        numBit  = ( ( 10 + bit_offset_value ) % BIT_PER_BYTE );
        val = 0x80u >> numBit;

        g_PreparationProfileFlags[ numByte ] |= val;

        /*
         * if( !expression_value ) g_PreparationProfileFlags[ numByte ] &= (~val);
         */
        DIAG_LOG_INFO(g_rnc_diag_handle, ("After  0x%02X %02X %02X %02X %02X %02X %02X %02X",
                                            g_PreparationProfileFlags[ 0 ],
                                            g_PreparationProfileFlags[ 1 ],
                                            g_PreparationProfileFlags[ 2 ],
                                            g_PreparationProfileFlags[ 3 ],
                                            g_PreparationProfileFlags[ 4 ],
                                            g_PreparationProfileFlags[ 5 ],
                                            g_PreparationProfileFlags[ 6 ],
                                            g_PreparationProfileFlags[ 7 ]));

        /* g_PreparationProfilesStorage */
        numByte = profile_id / BIT_PER_BYTE;
        numBit  = profile_id % BIT_PER_BYTE;
        val = 0x01u << numBit;

        g_PreparationProfilesStorage[ numByte ] |= val;
        /*
         * if( !expression_value ) g_PreparationProfilesStorage[ numByte ] &= (~val);
         */
    }
E_EXIT:
    return status;
}

/* RNC_PBF_GetCurrentProfileFlags return pointer to profile bitmask for the #LDAI_TMS_ADDRESSING_TYPE_PROFILE type.
 * Array have length LDAI_TMS_PROFILE_FLAG_ARRAY_SIZE. The top bit ten (1 byte + 2 MSBs) bits are not used.
 *                                                                                                              */
uint8_t* RNC_PBF_GetCurrentProfileFlags(void)
{
    uint8_t* p = NULL;
    DIAG_DECLARE_FUNCTION("RNC_PBF_GetCurrentProfileFlags");

    E_CND(true==g_is_inited);
    p = &(g_CurrentProfileFlags[ 0 ]);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Current Profile Flags: 0x%02X %02X %02X %02X %02X %02X %02X %02X",
                                        p[ 0 ], p[ 1 ], p[ 2 ], p[ 3 ],
                                        p[ 4 ], p[ 5 ], p[ 6 ], p[ 7 ]));

E_EXIT:
    return p;
}

void RNC_PBF_EnableFilter(void)  { g_is_enable_filter = true; }
void RNC_PBF_DisableFilter(void) { g_is_enable_filter = false; }

bool RNC_PBF_CheckProfile(uint16_t profile_id)
{
    uint16_t    numByte;
    uint8_t     numBit;
    uint8_t     val;
    bool        result = false;
    DIAG_DECLARE_FUNCTION("RNC_PBF_CheckProfile");

    E_CND(true==g_is_inited);
    numByte = profile_id / BIT_PER_BYTE;
    numBit  = profile_id % BIT_PER_BYTE;
    val = 0x01u << numBit;
    result = g_is_enable_filter && ( g_CurrentProfilesStorage[ numByte ] & val );

E_EXIT:
    DIAG_LOG_INFO(g_rnc_diag_handle, ("profile_id:%u result:%s", profile_id, result?"true":"false"));
    return result;
}

