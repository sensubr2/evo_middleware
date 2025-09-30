
#ifdef BISS_SUPPORT
#define BISS_CA_SYSTEM_ID  (0x2600)
#endif /*BISS_SUPPORT*/

#define MPEG_1_VIDEO        0x01
#define MPEG_2_VIDEO        0x02
#define MPEG_1_AUDIO        0x03
#define MPEG_2_AUDIO        0x04
#define PRIVATE_SECTIONS    0x05
#define STREAM_PRIVATE_DATA 0x06
#define MPEG_4_PART2_VIDEO  0x10
#define MPEG_4_VIDEO        0x1B
#define HEVC_VIDEO          0x24
#define MPEG_4_AUDIO        0x1C
#define MPEG_4_AAC_AUDIO    0x11
#define MPEG_2_AAC_AUDIO    0x0F
#define STREAM_ATSC_AC3     0x81
#define STREAM_ATSC_AC3_PLUS 0x87

/* Only DSMCC_sections with table_id 0x3B and 0x3C shall
be contained within Transport Stream packets of
stream_type 0x0B. see ISO/IEC 13818 Part 6 */
#define DSMCC_DATA          0x0B

/* Proprietary defined stream types */
#define SYNC_DATA_422       0xF0
#define ASYNC_DATA_232      0xF1

#define DT_CA               0x09
#define DT_TELETEXT         0x56
#define DT_SUBTITLES        0x59
#define DT_PRIVATE_TRIGGER  0xE8
#define DT_FECM_PAYLOAD     0x81
#define DT_CA_GROUP         0x89
#define DT_CURRENCY         0x87
#define DT_SPECIFIC_PRICE   0x88
#define DT_AC3_DVB_AUDIO    0x6A
#define DT_AC3_PLUS_DVB_AUDIO    0x7A

#define SIZEOF_CA_SYSTEM_ID 2
#define SIZEOF_CA_PID   2
#define OUTER_DESCRIPTORS_PMT_BYTE_OFFSET 12 /* bytes */
#define PROGRAM_NUMBER_PMT_BYTE_OFFSET  3 /* bytes */
#define BITS_IN_PROGRAM_NUMBER   16 /* bits */

#define SECTION_LENGTH_PMT_BYTE_OFFSET  1 /* bytes */
#define BITS_IN_SECTION_LENGTH 12 /* bits */

#define VERSION_NUMBER_PMT_BYTE_OFFSET 5 /* bytes */
#define BITS_IN_VERSION_NUMBER 5 /* bits */
#define VERSION_NUMBER_BITS_OFFSET_LEFT 1/* number of bits offset left of byte boundary */

#define PROGRAM_INFO_LENGTH_PMT_BYTE_OFFSET 10 /* bytes */
#define BITS_IN_PROGRAM_INFO_LENGTH  12 /* bits */

#define BITS_IN_ES_INFO_LENGTH  12 /* bits */
#define BITS_IN_PID   13 /* bits */
#define BITS_IN_ELEMENTARY_PID 13
#define BITS_IN_CA_PID 13

#define SIZEOF_CRC_32   4 /* bytes */
#define SIZEOF_DESCRIPTOR_TAG   1 /* bytes */
#define SIZEOF_DESCRIPTOR_LENGTH    1 /* bytes */
#define SIZEOF_DESCRIPTOR_HEADER    SIZEOF_DESCRIPTOR_TAG + SIZEOF_DESCRIPTOR_LENGTH

#define GET_UBYTE(p_byte)   ((UBYTE)*(p_byte))
#define GET_USHORT(p_byte)  (USHORT)((USHORT)*(p_byte) << 8 | *(p_byte+1))
#define GET_12BIT(p_byte)  (USHORT)((USHORT)(*(p_byte) & 0x0F) << 8 | *(p_byte+1))
#define GET_24BIT(p_byte)   (int)((int)*p_byte<<16 | (int)*(p_byte+1)<<8 | *(p_byte+2))
#define GET_ULONG(p_byte)   (ULONG)((ULONG)*(p_byte) << 24 | (ULONG)*(p_byte+1) << 16 |\
                                    (ULONG)*(p_byte+2) << 8 | *(p_byte+3))

#define MASK(num_bits)      ~(-1 << num_bits)

#define TRIM_ON_BYTE_BNDRY(byte, field)     (byte & MASK(BITS_IN_##field))
#define TRIM_OFF_BYTE_BNDRY(byte, field)    ((*byte & MASK(BITS_IN_##field + field##_BITS_OFFSET_LEFT)) >> field##_BITS_OFFSET_LEFT)

#define PMT_UBYTE(PMT_BASE, field)      (GET_UBYTE(PMT_BASE+field##_PMT_BYTE_OFFSET) & MASK(BITS_IN_##field + field##_BITS_OFFSET_LEFT)) >> field##_BITS_OFFSET_LEFT
#define PMT_USHORT(PMT_BASE, field)     (GET_USHORT(PMT_BASE+field##_PMT_BYTE_OFFSET) & MASK(BITS_IN_##field))
#define TRIM_USHORT(p_byte, num_bits)   (GET_USHORT(p_byte) & MASK(num_bits))
#define TRIM_ULONG(p_byte, num_bits)    GET_ULONG(p_byte) & MASK(num_bits)

#define SECTION_LENGTH_CAT_BYTE_OFFSET  1 /* bytes */
#define CAT_USHORT(CAT_BASE, field)     GET_USHORT(CAT_BASE+field##_CAT_BYTE_OFFSET) & MASK(BITS_IN_##field)
#define CA_HEADER_SIZE                  8 /* bytes */


typedef struct
{
    UBYTE tag;
    UBYTE length;
} DESCRIPTOR_HEADER;

typedef struct
{
    UBYTE stream_type;
    UBYTE elementary_PID[2];
    UBYTE length[2];
    UBYTE descriptors[1];
} DVB_ES_INFO;

#define SIZEOF_ES_INFO_HEADER   5

typedef struct
{
    UBYTE tag;
    UBYTE length;
    UBYTE CA_system_ID[SIZEOF_CA_SYSTEM_ID];
    UBYTE CA_PID[SIZEOF_CA_PID];
    UBYTE private_data_byte[1];
} CA_DESCRIPTOR;

#if 0
typedef struct
{
    const CA_PSI_TABLE_ACCESS *control;
    /* private attributes */
    UBYTE *program_map_section;
    BOOLEAN program_changed;
    BOOLEAN pmt_version_update;
    UBYTE  *end_of_section; /* pointer to end of program map section */
    USHORT program_info_length;
    USHORT CA_system_ID;
    CA_DESCRIPTOR *default_CA_descriptor;
    UBYTE *first_es_info_loop;
    DVB_ES_INFO *ES_info;
    CA_DESCRIPTOR *CA_descriptor;
} PMT_ACCESS;
#endif

const UBYTE *FindDescriptor(const UBYTE *p_descriptor, USHORT es_info_length, UBYTE descriptor_tag);
CA_DESCRIPTOR *FindCaDescriptor(const UBYTE *p_descriptor, USHORT es_info_length,
    USHORT ca_system_id, BOOLEAN *other_CA_system_found);
CA_DESCRIPTOR *FindOtherNDSCaDescriptor(const UBYTE *p_descriptor, USHORT descriptors_length,
    BOOLEAN *other_CA_system_found);
#ifdef VG_SESSION_SUPPORT
CA_DESCRIPTOR *FindPassageDescriptor(const UBYTE *p_descriptor, USHORT descriptors_length);
#else
CA_DESCRIPTOR *FindPassageDescriptor(const UBYTE *p_descriptor, USHORT descriptors_length,
	USHORT ca_system_id);
#endif

void search_for_non_NDSCaDescriptor(const UBYTE *p_descriptor, USHORT descriptors_length, USHORT *count_unknown_CAsysID);

#ifdef CI_SUPPORT
BOOLEAN CheckNdsCaSystemId(const UBYTE *p_descriptor,
                            USHORT descriptors_length);

BOOLEAN CheckCamCaSystemId(const UBYTE *p_descriptor,
                            USHORT descriptors_length);

#ifdef DISPLAY_CLEAR_MODE_OSD
void ProcessClearModeOsd(TAG connection, UBYTE osd_number);
#endif
#endif /*CI_SUPPORT*/
/*void PMT_UpdateAccessControl(PMT_ACCESS *pmt, const CA_PSI_TABLE_ACCESS *control);
UBYTE *PMT_OpenAccess(PMT_ACCESS *pmt, USHORT ca_id);
CA_DESCRIPTOR *PMT_AccessCADescriptor(PMT_ACCESS *this, USHORT es_pid);
void PMT_CloseAccess(PMT_ACCESS *pmt);*/

