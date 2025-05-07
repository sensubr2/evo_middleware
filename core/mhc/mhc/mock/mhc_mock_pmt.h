
#ifdef __cplusplus

extern "C" {

#endif

#ifndef __MHC_MOCK_PMT_H__
#define __MHC_MOCK_PMT_H__


/*****************************************************************************
*                               Defines Area                             *
*****************************************************************************/

#define MAX_SECTION_SYNTAX_IN_ONE_DBID     (5)

/*****************************************************************************
*                               Enumaration Area                             *
*****************************************************************************/


typedef enum
{
    MHC_MOCK_PMT_STREAM_TYPE_START,
    MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_2AUDIO_NO_MHC,      /**< PMT with 1 video, audio & no MHC data. */
    MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_1MHC_PID1,   /**< PMT with 1 vidoe, audio & MHC on PID 1. */
    MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1_AUDIO_1MHC_PID2,  /**< PMT with 1 video, audio & MHC on PID 2. */
    MHC_MOCK_PMT_STREAM_TYPE_1VIDEO_1AUDIO_2MHC,        /**< PMT with 1 vidoe, audio & 2 MHC's. */
    MHC_MOCK_PMT_STREAM_TYPE_END,
}MHC_MOCK_PMT_STREAM_TYPE;


/*****************************************************************************
*                               Structure Area                               *
*****************************************************************************/

typedef struct _MHC_MOCK_PMT_INFO_
{
    uint16_t        program_number;
    uint8_t         version_number;
    uint8_t         section_number;
    uint8_t         last_section_number;
    uint16_t        pcr_pid;
    uint16_t        program_info_length;
    uint8_t         program_info_data;
    uint16_t        testcase_id; /* check MHC_MOCK_PMT_STREAM_TYPE */
} MHC_MOCK_PMT_INFO;

typedef struct _MHC_PRIVATE_SECTION_INFO_
{
    uint16_t        data_broadcast_id;
    uint16_t        pid;
    uint8_t         section_syntax[MAX_SECTION_SYNTAX_IN_ONE_DBID];
    uint16_t        usage[MAX_SECTION_SYNTAX_IN_ONE_DBID];
    uint8_t         contains_root[MAX_SECTION_SYNTAX_IN_ONE_DBID];
    uint8_t         xtv_flags[MAX_SECTION_SYNTAX_IN_ONE_DBID];
    uint8_t         timeout_mantissa[MAX_SECTION_SYNTAX_IN_ONE_DBID];
    uint8_t         timeout_exponent[MAX_SECTION_SYNTAX_IN_ONE_DBID];
    uint8_t         data_byte_length[MAX_SECTION_SYNTAX_IN_ONE_DBID];
    uint8_t         data_byte_data[MAX_SECTION_SYNTAX_IN_ONE_DBID];
} MHC_PRIVATE_SECTION_INFO;

/*****************************************************************************
*                               Extern variable                              *
*****************************************************************************/


/*****************************************************************************
*                               MACROS                                       *
*****************************************************************************/


/*****************************************************************************
*                               Function Prototypes                          *
*****************************************************************************/

void MHC_MOCK_PMT_CreateSection (
                    MHC_MOCK_PMT_INFO * pmt_info,
                    uint8_t *           pmt_section,
                    uint16_t *          pmt_section_length );


#endif /* __MHC_MOCK_PMT_H__ */

#ifdef __cplusplus

}

#endif

