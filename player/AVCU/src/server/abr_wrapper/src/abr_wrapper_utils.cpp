#include <functional>
#include <stdint.h>
#include "dvb.h"
#include "avcu_common.h"
#include "avcu_config.h"
#include "safe_lib.h"
#include "safec_str_lib.h"
#include "abr_wrapper_utils.hpp"
#include "abr_wrapper_common_types.hpp"


#define MILLISECONDS_IN_SECOND (1000U)
#define NANOSECONDS_IN_MILLISECOND (1000000U)

using namespace avcu;
using namespace AbrWrapper::Utils;


/* stream type */
#define DVB_DT_EAC3_DVB_AUDIO_STREAM        (0x7AU)
#define DVB_DT_AC3_DVB_AUDIO_STREAM         (0x6AU)

#define MPEG_DT_ISO_639_LANGUAGE            (0x0AU)

#define ABR_WRAPPER_UTILS_MAX_PMT_SECTION_SIZE  (512u) /* Allow extra space for AVCU to patch in extra descriptors / tracks */
#define ABR_WRAPPER_UTILS_TS_PACKET_SIZE        (188u)
#define ABR_WRAPPER_UTILS_PACKET_HEADER_SIZE    (4u)
#define TOTAL_BYTES_FOR_SECTION_CRC             ( 4/*CRC data in RPCHOF format, 4 bytes*/ )

#define ISO_639_2B_LANG_SIZE                    (4)

static bool validate_mpeg_section(
                                           uint8_t       section_header_byte,
                                           const uint8_t *p_buffer,
                                           uint32_t       buffer_length,
                                           const uint8_t **next_p,
                                           uint32_t       *next_length);

static uint32_t extract_section_from_TS_packet(const unsigned char * p_packet,
                                                            uint32_t              packet_length,
                                                            unsigned char *       p_section_buff,
                                                            uint32_t              buff_len);

static void parse_pmt( uint8_t *p_pmt, uint32_t pmt_length, AVCU_PMT_DATA *p_pmt_data);

/**< Length is bottom 12 bits in 16 bit of the section. */
static inline uint32_t extract_sectionlength_fromsection(const unsigned char *p_section)
{
    uint32_t length;

    length  = p_section[0] << 8u;
    length |= p_section[1];
    length &= 0x0FFFu;

    return length;
}

static bool validate_mpeg_section(uint8_t section_header_byte,
                                  const uint8_t *p_buffer,
                                  uint32_t buffer_length,
                                  const uint8_t **next_p,
                                  uint32_t *next_length)
{
    bool isValid = false;
    const uint32_t SectionCRC32Length  = 4u;
    const uint32_t SectionHeaderLength = 3u; /* [0] Table ID
                                              * [1] 0..3 Reserved
                                              *     4..7 Length[1]
                                              * [2] Length[0]
                                              */

    DIAG_DECLARE_FUNCTION("validate_mpeg_section");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    /* Sanity check that there is enough length in the buffer to process the 3 byte header and 4 byte crc*/
    if (buffer_length < SectionHeaderLength)
    {
        DIAG_LOG_WARN(gAvcuSegmentId, ("buffer_length:%u not large enough to have a valid section header", buffer_length));
    }
    else if (section_header_byte != p_buffer[0])
    {
        DIAG_LOG_WARN(gAvcuSegmentId, ("TableID:0x%02x does not indicate section", p_buffer[0]));
    }
    else if (buffer_length < (SectionHeaderLength + SectionCRC32Length))
    {
        DIAG_LOG_WARN(gAvcuSegmentId, ("buffer_length:%u is not large enough for a section header and CRC", buffer_length));
    }
    else
    {
        /* To get here the TableID is valid and sectionLength is large enough to validate the CRC32 without overflowing the buffer */
        uint32_t sectionLength                 = extract_sectionlength_fromsection(&(p_buffer[1]));
        uint32_t numberOfBytesInCurrentSection = SectionHeaderLength + sectionLength; /* Index of first byte in next section */

        if (buffer_length < numberOfBytesInCurrentSection)
        {
            DIAG_LOG_WARN(gAvcuSegmentId, ("buffer_length:%u is not large enough for given numberOfBytesInCurrentSection:%u", buffer_length, numberOfBytesInCurrentSection));
        }
        else if (numberOfBytesInCurrentSection < SectionCRC32Length)
        {
            DIAG_LOG_WARN(gAvcuSegmentId, ("numberOfBytesInCurrentSection:%u is not large enough for a CRC32", numberOfBytesInCurrentSection));
        }
        else
        {
            isValid = true;

            /* If provided populate the pointers to the next section */
            if (NULL != next_length)
            {
                *next_length = buffer_length - numberOfBytesInCurrentSection;
            }
            if (NULL != next_p)
            {
                *next_p      = &(p_buffer[numberOfBytesInCurrentSection]);
            }
        }
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, isValid);
    return isValid;
}

static AVCU_API_STREAM_ENCODING_TYPE convert_streamtype_2_avcu_codec( uint16_t stream_type )
{
    AVCU_API_STREAM_ENCODING_TYPE codec_type;

    switch ( stream_type )
    {
        case MPEG_1_AUDIO:
        case MPEG_2_AUDIO:
            codec_type = AVCU_API_STREAM_ENCODING_TYPE_A_MP3;
            break;
        case MPEG_4_AAC_AUDIO:
        case MPEG_2_AAC_AUDIO:
            codec_type = AVCU_API_STREAM_ENCODING_TYPE_A_AAC;
            break;
        case MPEG_4_PART2_VIDEO:
        case MPEG_4_VIDEO:
            codec_type = AVCU_API_STREAM_ENCODING_TYPE_V_AVC;
            break;
        case HEVC_VIDEO:
            codec_type = AVCU_API_STREAM_ENCODING_TYPE_V_HEVC;
            break;
        default:
            codec_type = AVCU_API_STREAM_ENCODING_TYPE_UNDEF;
            break;
     }

    return codec_type;
}

inline void convert_to_iso639_2_code( const uint8_t *in_lang,uint8_t *out_lang )
{
    SYSTEMLANG_ISO639 syslang;
    SYSTEMLANG_ISO639_CODE  iso639;

    if( ( in_lang != NULL ) && ( out_lang != NULL ) )
    {
        if((in_lang[SYSTEMLANG_BYTES_IN_ISO639_CODE-1] == '\0') ||
        (in_lang[SYSTEMLANG_BYTES_IN_ISO639_CODE-1] == ' ' ))
        {
            if( SYSTEMLANG_STATUS_OK == SYSTEMLANG_MapIso639((uint8_t *)in_lang, &syslang) )
            {
                if( SYSTEMLANG_STATUS_OK == SYSTEMLANG_GetIso639Code( syslang , &iso639 ) )
                {
                    (void)memcpy((void*)out_lang,(void*)iso639.code, AVCU_API_LANG_CODE_SIZE);
                }
            }
        }
    }
}

static uint32_t extract_section_from_TS_packet(const unsigned char * p_packet,
                                                            uint32_t              packet_length,
                                                            unsigned char *       p_section_buff,
                                                            uint32_t              buff_len)

{
    DIAG_DECLARE_FUNCTION("extract_section_from_TS_packet");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    unsigned short  adaptation_field_length = 0u;
    uint32_t        section_len = 0u;

    if ((NULL != p_packet) && (ABR_WRAPPER_UTILS_TS_PACKET_SIZE == packet_length))
    {
        if (p_packet[3] & 0x20)
        {
            adaptation_field_length = p_packet[4] + 1;
        }
        else
        {
            adaptation_field_length = 0U;
        }

        /* Section starts at packet[5 + adaptation_field_length] where adaptation_field_length may be 0 */
        section_len = extract_sectionlength_fromsection(&p_packet[adaptation_field_length + 5 + 1]); /* Section size is lower 3 nibbles at offset 1 in section */
        section_len += 3u;      /* 3 bytes header (Tag, length) */

        if ((ABR_WRAPPER_UTILS_PACKET_HEADER_SIZE + adaptation_field_length + section_len) > ABR_WRAPPER_UTILS_TS_PACKET_SIZE)
        {
            section_len = 0u;
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Section exceeds single packet"));
        }
        else if (section_len > buff_len)
        {
            section_len = 0u;
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Section buffer provided too small"));
        }
        else if (!validate_mpeg_section(p_packet[adaptation_field_length + 5], /* ignore check on id byte */
                                        (const uint8_t *)&p_packet[adaptation_field_length + 5],
                                        section_len,
                                        NULL, NULL))
        {
            section_len = 0u;
            DIAG_LOG_ERROR(gAvcuSegmentId, ("Not a valid section"));
        }
        else
        {
            memcpy(p_section_buff,&p_packet[adaptation_field_length + 5], section_len);
        }

    }
    else
    {
        DIAG_LOG_ERROR(gAvcuSegmentId, ("TS packet: address 0x%08X length %u", p_packet, packet_length));
    }

    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);

    return section_len;
}



uint64_t AbrWrapper::Utils::get_time_in_ms(void)
{
    SYSTEMUTIL_SYNC_timespec ts;
    uint64_t time_ms = 0llu;

    if(SYSTEMUTIL_SYNC_GetTime(&ts) == SYSTEMUTIL_STATUS_OK)
    {
        time_ms = (uint64_t)ts.tv_sec * MILLISECONDS_IN_SECOND + (uint64_t)ts.tv_nsec / NANOSECONDS_IN_MILLISECOND;
    }

    return time_ms;
}

void AbrWrapper::Utils::parse_pmt (const unsigned char * p_packet, uint32_t packet_length,AVCU_PMT_DATA *p_pmt_data)
{

    DIAG_DECLARE_FUNCTION("parse_pmt");
    DIAG_LOG_FN_ENTRY(gAvcuSegmentId);

    uint8_t         *ptr_to_pmt_section;
    /*section length */
    uint32_t        section_length = 0;
    uint32_t        bytes_from_section_length = 0;
    /*program info length:*/
    uint32_t        program_info_length = 0;
    /*ES related information. */
    uint8_t         *p_es_info = NULL;
    uint32_t        es_information_length =0;
    uint32_t        bytes_used_for_ES_analysis = 0;
    uint16_t        es_info_length = 0;
    uint8_t         *es_info;
    uint8_t         pmt[ABR_WRAPPER_UTILS_MAX_PMT_SECTION_SIZE];

    uint32_t pmt_section_length = extract_section_from_TS_packet(p_packet,packet_length,pmt,ABR_WRAPPER_UTILS_MAX_PMT_SECTION_SIZE);

    if(pmt_section_length > 0)
    {
        ptr_to_pmt_section = &pmt[0];
        /* ptr_to_pmt_section[0] is table id */
        /* ptr_to_pmt_section[1 & 2] is sync flag & section length */
        section_length = ((ptr_to_pmt_section[++bytes_from_section_length] & 0x0F) << 8);
        section_length |= ptr_to_pmt_section[++bytes_from_section_length];
        DIAG_LOG_INFO(gAvcuSegmentId, ("section length = %d", section_length));

        if( section_length > 0 )
        {
            /* ptr_to_pmt_section[3 & 4] is ext id
             * ptr_to_pmt_section[5] is flag & version
             * ptr_to_pmt_section[6] is section number
             * ptr_to_pmt_section[7] is last section number
             * ptr_to_pmt_section[8 & 9] is pcr pid
             * ptr_to_pmt_section[10 & 11] is program info length
             */
            bytes_from_section_length += 7;
            program_info_length = ((ptr_to_pmt_section[++bytes_from_section_length] & 0x0F) << 8);
            program_info_length |= ptr_to_pmt_section[++bytes_from_section_length];
            ++bytes_from_section_length;
            bytes_from_section_length += program_info_length;

            /*ES related information. */
            p_es_info = &ptr_to_pmt_section[bytes_from_section_length];
            es_information_length = section_length - bytes_from_section_length - TOTAL_BYTES_FOR_SECTION_CRC/*CRC data in RPCHOF format, 4 bytes*/;
            DIAG_LOG_INFO(gAvcuSegmentId, ("program_info_length = %d bytes_from_section_length = %d remaining bytes = %d es len = %d"
                                                                , program_info_length
                                                                , bytes_from_section_length
                                                                , section_length - bytes_from_section_length
                                                                , es_information_length));
            p_pmt_data->num_es_data = 0;
            /* parse ES data */
            while(bytes_used_for_ES_analysis < es_information_length )
            {
                uint32_t bytes_from_es_info = 0;
                uint32_t es_info_len = 0;
                AVCU_ES_DATA *es_data = &p_pmt_data->es_data[p_pmt_data->num_es_data];
                uint8_t *des_data;
                /*p_es_info[0] stream type*/
                es_data->stream_type  = p_es_info[bytes_from_es_info];

                es_data->encodingType = convert_streamtype_2_avcu_codec(es_data->stream_type);

                /*p_es_info[ 1 & 2 ] es pid */
                es_data->es_pid  = ((p_es_info[++bytes_from_es_info] & 0x001F) << 8);
                es_data->es_pid |=  (p_es_info[++bytes_from_es_info] & 0x00FF);

                /*p_es_info[ 3 & 4 ] es length */
                es_info_length  = ((p_es_info[++bytes_from_es_info] & 0x0000000F) << 8);
                es_info_length |= (p_es_info[++bytes_from_es_info] & 0x000000FF);
                ++bytes_from_es_info;

                bytes_used_for_ES_analysis += (bytes_from_es_info + es_info_length);

                if( es_info_length != 0 )
                {
                    /* copy the all private des data */
                    es_info = (uint8_t *)AVCU_MEM_malloc(es_info_length);
                    if( NULL != es_info )
                    {
                        if( EOK != memcpy( es_info, p_es_info+bytes_from_es_info, es_info_length))
                        {
                            DIAG_LOG_ERROR(gAvcuSegmentId, ("failed to copy es data"));
                        }
                    }
                    else
                    {
                        es_info_length = 0;
                    }
                }
                else
                {
                    es_info = NULL;
                }
                es_info_len = es_info_length;
                des_data = es_info;
                /* parse descriptor */
                while( es_info_len > 0 )
                {
                    uint32_t   process_es_info = 0;
                    /*es_data[ 0 ] des tag */
                    uint16_t   des_tag = des_data[process_es_info];
                    /*es_data[ 1 ] des length */
                    uint8_t    des_len = des_data[++process_es_info];

                    ++process_es_info;
                    /* copy the language es_data[ 2-n ] des data */
                    if( des_tag == MPEG_DT_ISO_639_LANGUAGE )
                    {
                        if( EOK != memcpy(es_data->lang,des_data+process_es_info,ISO_639_2B_LANG_SIZE))
                        {
                            DIAG_LOG_ERROR(gAvcuSegmentId, ("failed to copy language code"));
                        }
                        else
                        {
                            /* convert 2 character language codes to 3 character language codes */
                            convert_to_iso639_2_code( (uint8_t *)es_data->lang,(uint8_t *)es_data->lang );
                        }
                    }
                    else if( ( des_tag == DVB_DT_EAC3_DVB_AUDIO_STREAM ) ||\
                             ( des_tag == DVB_DT_AC3_DVB_AUDIO_STREAM ) )
                    {
                        es_data->encodingType = convert_streamtype_2_avcu_codec(des_tag);
                    }

                    es_info_len -= ( process_es_info + des_len );
                    /* move pointer to next descriptor */
                    des_data += ( process_es_info + des_len );
                }
                /* move pointer to next es info */
                p_es_info += ( bytes_from_es_info + es_info_length );
                /* increase the number of es count*/
                ++p_pmt_data->num_es_data;
                DIAG_LOG_INFO(gAvcuSegmentId,("ES[%u] Type[%#x] PID[%#x] ES len[%u] Lang[%s] codec[%#x]"
                         , p_pmt_data->num_es_data
                        , es_data->stream_type
                        , es_data->es_pid
                        , es_info_length
                        , es_data->lang
                        , es_data->encodingType));
                if(NULL != es_info)
                {
                    AVCU_MEM_free(es_info);
                }
            }
        }
    }
    DIAG_LOG_FN_EXIT(gAvcuSegmentId, 0);
}

