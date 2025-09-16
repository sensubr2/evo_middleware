#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#ifndef SPINTO_PROBLEMS
#include <stropts.h> /* ioctl */
#else
#include <sys/ioctl.h> /* ioctl */
#endif
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
/* #include <spawn.h> */
#include <poll.h>
#include <errno.h>

/* #define CDI_IOCTL_DEFINITIONS   "nds/ioctl_magic.h" */

#include <audiodecoder.h>
#include <videodecoder.h>
#include <demuxcommon.h>
#include <demuxtpidfilter.h>
#include <demuxsectionfilter.h>

#include "mpeg_dvb.h"

#define OUTPUT_DEBUG_INFO
#define UNREFERENCED_PARAMETER(x) (x)=(x)


#define BITS_TO_BYTES                   (3)
#define BITBYTE_MASK                    (7)
#define BITS_IN_THREE_BYTES             (24)
#define BITS_IN_THREE_NIBBLES           (12)
#define BITS_IN_SHORT                   (16)
#define BITS_IN_BYTE                    ((uint16_t)(8))
#define BYTE_OFFSET                     (256)
#define SHORT_OFFSET                    (65536)
#define BITS_IN_BCD                     (4)
#define BCD_MASK                        (0xf)
#define BCD_SHIFT                       (BITS_IN_BCD)
#define BCD_SEC                         (1)
#define BCD_TENS_SEC                    (10)
#define BCD_MIN                         (60)
#define BCD_TENS_MIN                    (600)
#define BCD_HOURS                       (3600)
#define BCD_TENS_HOURS                  (36000)

#define NAME_MAX_SIZE                   (250)

#define STRING_TERMINATOR '\0'
#define MIN_STANDARD_BUFFER_LENGTH  (1)
#define STANDARD_TERMINATOR_LENGTH  (1)
#define DVB_LATIN5_PRE              (0x05)
#define BLNK (0x20) /* space*/

static const uint8_t BIT_VALUES[] = {128, 64, 32, 16, 8, 4, 2, 1};

static char safe_char[256] = {
BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,
BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,
0x20,0x21,BLNK,0x23,0x24,0x25,BLNK,0x27,BLNK,BLNK,BLNK,BLNK,0x2c,BLNK,0x2e,BLNK,
0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x37,0x38,0x39,0x3a,0x3b,BLNK,BLNK,BLNK,BLNK,
BLNK,0x41,0x42,0x43,0x44,0x45,0x46,0x47,0x48,0x49,0x4a,0x4b,0x4c,0x4d,0x4e,0x4f,
0x50,0x51,0x52,0x53,0x54,0x55,0x56,0x57,0x58,0x59,0x5a,BLNK,BLNK,BLNK,BLNK,BLNK,
BLNK,0x61,0x62,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x6a,0x6b,0x6c,0x6d,0x6e,0x6f,
0x70,0x71,0x72,0x73,0x74,0x75,0x76,0x77,0x78,0x79,0x7a,BLNK,BLNK,BLNK,BLNK,BLNK,
BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,
BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,
BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,
BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,
BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,
BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,
BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,
BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK,BLNK
};

static void ProcessTableHeader(uint8_t* p_section_mem, unsigned int *i, unsigned int *section_length);
static uint16_t RetrieveThreeNibblesFromSectioni(uint8_t *inbytes, int *bits_processed);
static uint16_t RetrieveShortFromSectioni(uint8_t *inbytes, int *bits_processed);
static uint32_t RetrieveThreeBytesFromSectioni(uint8_t *inbytes, int *bits_processed);
static uint32_t BcdTimeToBinary(uint32_t bcd);
static uint16_t GetTimeDate(uint32_t *current_time, uint16_t *current_date, uint8_t *section);

static unsigned int getPMTPidForService(int service_idx);
static unsigned int getPIDForStreamType(unsigned int stream_type);
static int openWaitAndReadDemuxMpegSectionFilter(char *table_name, DemuxSectionfilter *dmxfiltParams, uint32_t pid, int buffer_size, int timeout_ms, uint8_t **pp_section_mem, unsigned int *psection_length);

/*---------------------------------------------------------------------------*/

static void ProcessTableHeader(uint8_t* p_section_mem, unsigned int *i, unsigned int *section_length)
{
    int table_id;
    int section_syntax_indicator;
    int version_number;
    int current_next_indicator;
    int section_number;
    int last_section_number;
    int table_id_ext1;

    table_id = p_section_mem[i[0]];
    i[0]++;
    section_syntax_indicator = ((p_section_mem[i[0]] / 128) & 0x01);
    section_length[0] = (((p_section_mem[i[0]] * 256) + p_section_mem[i[0] + 1]) & 0x0fff);
    i[0] += 2;

    table_id_ext1 = ((p_section_mem[i[0]] * 256) + p_section_mem[i[0] + 1]);
    i[0] += 2;

    version_number = ((p_section_mem[i[0]] / 2) & 0x1f);
    current_next_indicator = (p_section_mem[i[0]] & 0x01);
    i[0]++;
    section_number = p_section_mem[i[0]];
    i[0]++;
    last_section_number = p_section_mem[i[0]];
    i[0]++;

#ifdef OUTPUT_DEBUG_INFO
    printf("Zapper: MPEG Table ID=0x%x; SS_IND=0x%x; EXT1=0x%x; VER=0x%x; CN_IND=0x%x; LEN=0x%x; SN=0x%x; LSN=0x%x\n",
            table_id, section_syntax_indicator, table_id_ext1, version_number, current_next_indicator,
            section_length[0], section_number, last_section_number);
#endif

    return;
}

/*-----------------------------------------------------------------------------
 -
 -  Function Name : RetrieveThreeNibblesFromSection
 -  Description   : Retrieves Three Nibbles from an array of bytes
 -
 -  Parameters    : uint8_t *inbytes Pointer to the start of the array of bytes
 -                  USHORT *bits_processed Pointer to the number of bits processed from array
 -  Changes       : USHORT *bits_processed Pointer to the number of bits processed from array
 -  Returns       : USHORT The three nibbles required
 -
 ----------------------------------------------------------------------------*/
static uint16_t RetrieveThreeNibblesFromSectioni(uint8_t *inbytes, int *bits_processed)
{
    uint16_t outval;
    uint16_t bits_used, byte_offset;
    uint16_t tot_bits, bit_shift, bits;
    uint8_t mask1= 0 ,mask2 = 0;

    byte_offset = (uint16_t)(bits_processed[0] >> BITS_TO_BYTES);
    bits_used = (uint16_t)(bits_processed[0] & BITBYTE_MASK);
    tot_bits = (uint16_t)(bits_used + BITS_IN_THREE_NIBBLES);
    bit_shift = (uint16_t)(BITS_IN_SHORT - tot_bits);
    for (bits = bits_used; bits < BITS_IN_BYTE;  bits++)
    {
        mask1 |= BIT_VALUES[bits];
    }
    for (bits = BITS_IN_BYTE; bits < tot_bits;  bits++)
    {
        mask2 |= BIT_VALUES[bits - BITS_IN_BYTE];
    }
    outval = (uint16_t)((((inbytes[byte_offset] & mask1 ) * BYTE_OFFSET)
                + (inbytes[byte_offset + 1] & mask2)) >> bit_shift);
    bits_processed[0] += BITS_IN_THREE_NIBBLES;
    return (outval);
}

/*-----------------------------------------------------------------------------
 -
 -  Function Name : RetrieveShortFromSection
 -  Description   : Retrieves Short from an array of bytes
 -
 -  Parameters    : uint8_t *inbytes Pointer to the start of the array of bytes
 -                  USHORT *bits_processed Pointer to the number of bits processed from array
 -  Changes       : USHORT *bits_processed Pointer to the number of bits processed from array
 -  Returns       : USHORT The Short required
 -
 ----------------------------------------------------------------------------*/
static uint16_t RetrieveShortFromSectioni(uint8_t *inbytes, int *bits_processed)
{
    uint16_t outval;

    outval = (uint16_t)((inbytes[(bits_processed[0] >> BITS_TO_BYTES)] * BYTE_OFFSET)
                + inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 1]);
    bits_processed[0] += BITS_IN_SHORT;
    return (outval);
}

/*-----------------------------------------------------------------------------
 -
 -  Function Name : RetrieveThreeBytesFromSection
 -  Description   : Retrieves Three Bytes from an array of bytes
 -
 -  Parameters    : uint8_t *inbytes Pointer to the start of the array of bytes
 -                  USHORT *bits_processed Pointer to the number of bits processed from array
 -  Changes       : USHORT *bits_processed Pointer to the number of bits processed from array
 -  Returns       : USHORT The three bytes required
 -
 ----------------------------------------------------------------------------*/
static uint32_t RetrieveThreeBytesFromSectioni(uint8_t *inbytes, int *bits_processed)
{
    uint32_t outval;

    outval = (uint32_t)((inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 0] * SHORT_OFFSET)
                + (inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 1] * BYTE_OFFSET)
                + (inbytes[(bits_processed[0] >> BITS_TO_BYTES) + 2]));
    bits_processed[0] += BITS_IN_THREE_BYTES;
    return (outval);
}

/*-----------------------------------------------------------------------------
 -
 -  Function Name : BcdTimeToBinary
 -  Description   : Convert 24-bit BCD Time format to Binary second's count
 -
 -  Parameters    : ULONG bcd 24 bits representing time in BCD format
 -  Changes       : None
 -  Returns       : ULONG 32 bit time in binary format
 -
 ----------------------------------------------------------------------------*/
static uint32_t BcdTimeToBinary(uint32_t bcd)
{
    uint32_t binary_time;

    binary_time = (bcd & BCD_MASK);
    bcd >>= BCD_SHIFT;
    binary_time += ((bcd & BCD_MASK) * BCD_TENS_SEC);
    bcd >>= BCD_SHIFT;
    binary_time += ((bcd & BCD_MASK) * BCD_MIN);
    bcd >>= BCD_SHIFT;
    binary_time += ((bcd & BCD_MASK) * BCD_TENS_MIN);
    bcd >>= BCD_SHIFT;
    binary_time += ((bcd & BCD_MASK) * BCD_HOURS);
    bcd >>= BCD_SHIFT;
    binary_time += ((bcd & BCD_MASK) * BCD_TENS_HOURS);
    return (binary_time);
}

/*---------------------------------------------------------------------------*/

static uint16_t GetTimeDate(uint32_t *current_time, uint16_t *current_date, uint8_t *section)
{
    uint16_t status;
    int bits_processed;
    int section_bytes_remaining;

    current_time[0] = 0;
    current_date[0] = 0;
    bits_processed = (8 + 1 + 3);
    section_bytes_remaining = (int)RetrieveThreeNibblesFromSectioni(section, &bits_processed);
    if (section_bytes_remaining == (8 - 3))
    {
        current_date[0] = RetrieveShortFromSectioni(section, &bits_processed);
        current_time[0] = BcdTimeToBinary(RetrieveThreeBytesFromSectioni(section, &bits_processed));
        status = 0;
    }
    else
    {
        status = 0xFFFF;
    }

    return (status);
}

/*---------------------------------------------------------------------------*/

static int ConvertFromDvbToUtf8(uint8_t * dvb_string, char* ret, int dvb_length, int max_app_length )
{
    int status = 0;
    int x;
    int copy_size;

    if(max_app_length >= MIN_STANDARD_BUFFER_LENGTH)
    {
        /*If buffer large enough to take whole DVB string and the single termination*/
        if(max_app_length > (dvb_length + STANDARD_TERMINATOR_LENGTH))
        {
            copy_size = dvb_length + STANDARD_TERMINATOR_LENGTH;
        }
        else /*Truncate the DVB string*/
        {
            copy_size = max_app_length;
        }

        if(dvb_string[0] == DVB_LATIN5_PRE)
        {
            copy_size--;
            for(x = 0; x < copy_size; x++)
            {
                ret[x] = safe_char[dvb_string[x + 1]];
            }
            ret[copy_size - STANDARD_TERMINATOR_LENGTH] = STRING_TERMINATOR;
        }
        else
        {
            if((dvb_string[0] >= 0x20) && (dvb_string[0] <= 0x7f))
            {
                for(x = 0; x < copy_size; x++)
                {
                    ret[x] = safe_char[dvb_string[x]];
                }
                ret[copy_size - STANDARD_TERMINATOR_LENGTH] = STRING_TERMINATOR;
            }

            else if((dvb_string[0] >= 0x80) && (dvb_string[0] <= 0x9f))
            {
                copy_size--;
                for(x = 0; x < copy_size; x++)
                {
                    ret[x] = safe_char[dvb_string[x + 1]];
                }
                ret[copy_size - STANDARD_TERMINATOR_LENGTH] = STRING_TERMINATOR;
            }
            /* needs work */
            else
            {
                ret = NULL;
                status = 1;
            }
        }
    }

    return(status);
}

/*---------------------------------------------------------------------------*/

static char *ExtractServiceDescriptor(uint8_t* p_section_mem, const unsigned int i, char *description)
{
    int r = i;
    int desc_length;
    int desc_tag;
    int service_type;
    int provider_length;
    int name_length;
    int max_size = 60;
    static char name[64];

    desc_tag = p_section_mem[r++];
    desc_length = p_section_mem[r++];
    service_type = p_section_mem[r++];
    sprintf(description+strlen(description), "Type=0x%x, ", service_type);

    provider_length = p_section_mem[r++];
    if (ConvertFromDvbToUtf8(&p_section_mem[r], name, provider_length, max_size) == 0)
    {
        sprintf(description+strlen(description), "Provider=%s, ", name);
    }
    r += provider_length;
    name_length = p_section_mem[r++];
    if (ConvertFromDvbToUtf8(&p_section_mem[r], name, name_length, max_size) == 0)
    {
        sprintf(description+strlen(description), "Name=%s", name);
    }
    return &name[0];
}

/*---------------------------------------------------------------------------*/

#define MAX_SERVICES    (64)
#define MAX_SERVICE_NAME_LEN    (16)

static int num_services = 0;
static unsigned int program_number[MAX_SERVICES];
static char program_name[MAX_SERVICES][MAX_SERVICE_NAME_LEN];
static unsigned int program_map_PID[MAX_SERVICES];

void parsePAT(uint8_t *p_section_mem, unsigned int section_length)
{
    unsigned int i=0;
    unsigned int len;

    num_services = 0;

    ProcessTableHeader(p_section_mem, &i, &len);

#ifdef OUTPUT_DEBUG_INFO
    printf("Zapper: PAT:\n");
#endif

    while(i < (section_length + MIN_SECTION_SIZE - 4))
    {
        program_number[num_services] = (int)((p_section_mem[i] << 8) + p_section_mem[i + 1]);
        i += 2;
        program_map_PID[num_services] = (int)(((p_section_mem[i] << 8) + p_section_mem[i + 1]) & 0x1fff);
        i += 2;
        if ((program_number[num_services] != 0) && (program_number[num_services] != 0xfffe))
        {
#ifdef OUTPUT_DEBUG_INFO
            printf("Zapper: \tProgram #%d: NUM=%d, PMT_PID=%d\n", num_services, program_number[num_services], program_map_PID[num_services]);
#endif
	    /* set program number as default program name
	       (will be used in the case that SDT is not available) */
	    snprintf(program_name[num_services], MAX_SERVICE_NAME_LEN,
		     "number %d", program_number[num_services]);
	    program_name[num_services][MAX_SERVICE_NAME_LEN-1] = '\0';
	    

            /* NB: If program_number == 0, PID is for NIT */
            num_services++;
            if (num_services >= MAX_SERVICES)
            {
                printf("Zapper: *W* Max number of managed programs has been reached!!!");
                break;
            }
        }
    }
}

/*---------------------------------------------------------------------------*/

int DVB_getNumServices()
{
    return num_services;
}

/*---------------------------------------------------------------------------*/

static unsigned int getPMTPidForService(int service_idx)
{
#ifdef OUTPUT_DEBUG_INFO
    printf("Zapper: getPMTPidForService(%d) returning %d\n", service_idx, program_map_PID[service_idx]);
#endif
    return program_map_PID[service_idx];
}

/*---------------------------------------------------------------------------*/

static uint32_t current_time = 0;
static uint16_t current_date = 0;

void parseTDTTOT(uint8_t *p_section_mem, unsigned int section_length)
{
    unsigned int i=0;
    unsigned int len;

    UNREFERENCED_PARAMETER(section_length);

    ProcessTableHeader(p_section_mem, &i, &len);

#ifdef OUTPUT_DEBUG_INFO
    printf("Zapper: TDT/TOT:\n");
#endif

    if (GetTimeDate(&current_time, &current_date, p_section_mem) == 0)
    {
#ifdef OUTPUT_DEBUG_INFO
        printf("Zapper: \ttime=0x%x\n", current_time);
        printf("Zapper: \tdate=0x%x\n", current_date);
#endif
    }
}

/*---------------------------------------------------------------------------*/

uint32_t getTimeFromStream()
{
    return current_time;
}

/*---------------------------------------------------------------------------*/

void parseSDT(uint8_t *p_section_mem, unsigned int section_length)
{
    unsigned int i=0;
    unsigned int len;
    int desc_tag;
    unsigned int orig_net_id, service_id;
    int descriptors_length, dl;
    char srv_description[256];
    char *srv_name;
    int idx;

    ProcessTableHeader(p_section_mem, &i, &len);

#ifdef OUTPUT_DEBUG_INFO
    printf("Zapper: SDT:\n");
#endif

    orig_net_id = ((p_section_mem[i]<<8) + p_section_mem[i+1]);
    i+=2;
    i++; /* reserved 8 bits */

    do
    {
        service_id = ((p_section_mem[i]<<8) + p_section_mem[i+1]);
        i+=2;
        sprintf(srv_description, "Service ID=%d, ", service_id);
        i++; /* reserved:6, EIT_schedule_flag:1, EIT_pf_flag:1 */
        descriptors_length = (((p_section_mem[i]<<8) + p_section_mem[i+1]) & 0x0FFF); /* running_status:3, free_CA_mode:1, desc_length:12 */
        i+=2;

        srv_name = "N/A";
        while (descriptors_length>0)
        {
            desc_tag = p_section_mem[i];
            dl = p_section_mem[i+1];
            if (desc_tag == 0x48)
            {
                srv_name = ExtractServiceDescriptor(p_section_mem, i, srv_description);
                if (srv_name == NULL || *srv_name == '\0')
                {
                    srv_name = "N/A";
                }
#ifdef OUTPUT_DEBUG_INFO
                printf("Zapper: \t%s\n", srv_description);
#endif
            }
            descriptors_length-=2; /* desc_tag and desc_length */
            descriptors_length-=dl;
            i+=2; /* skip desc_tag and desc_length */
            i+=dl;
        }

        for (idx = 0; idx < num_services; idx++)
        {
            if (program_number[idx] == service_id)
            {
                strncpy(program_name[idx], srv_name, MAX_SERVICE_NAME_LEN);
                program_name[idx][MAX_SERVICE_NAME_LEN-1] = '\0';
                break;
            }
        }
    }
    while(i < (section_length + MIN_SECTION_SIZE - 4));
}

/*---------------------------------------------------------------------------*/

#define MAX_STREAMS (30)
static int num_streams = 0;
static unsigned int PCR_PID = (unsigned int)-1;
static unsigned int ES_pid[MAX_STREAMS];
static unsigned int stream_type[MAX_STREAMS];

void parsePMT(uint8_t *p_section_mem, unsigned int section_length)
{
    unsigned int i=0;
    unsigned int len;
    int program_info_length;

    ProcessTableHeader(p_section_mem, &i, &len);

#ifdef OUTPUT_DEBUG_INFO
    printf("Zapper: PMT:\n");
#endif

    num_streams = 0;

    PCR_PID = (((p_section_mem[i] * 256) + p_section_mem[i + 1]) & 0x1fff);
    i += 2;
#ifdef OUTPUT_DEBUG_INFO
    printf("Zapper: \tPCR PID=%d\n",PCR_PID);
#endif
    program_info_length = (((p_section_mem[i] * 256) + p_section_mem[i + 1]) & 0x0fff);
    i += 2;
    i += program_info_length; /*// TODO - parse descriptor loop?*/
    while(i < (section_length + 3 - 4))
    {
        int ES_info_length;

        stream_type[num_streams] = p_section_mem[i];
        i++;
        ES_pid[num_streams] = (((p_section_mem[i] * 256) + p_section_mem[i + 1]) & 0x1fff);
        i += 2;
#ifdef OUTPUT_DEBUG_INFO
        printf("Zapper: \tStream Type=0x%x, ES_PID=%d\n", stream_type[num_streams], ES_pid[num_streams]);
#endif
        ES_info_length = (((p_section_mem[i] * 256) + p_section_mem[i + 1]) & 0x0fff);
        i += 2;
        i += ES_info_length; /*// TODO - parse ES descriptor loop?*/

        num_streams++;
    }
}

/*---------------------------------------------------------------------------*/

static unsigned int getPIDForStreamType(unsigned int streamType)
{
    int c;
    for (c=0; c<num_streams; c++)
    {
        if (stream_type[c] == streamType)
        {
            return ES_pid[c];
        }
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

static int f_demux_id = -1;
static int f_tschannel_id = -1;
static int f_tpidfilter_id = -1;

int DVB_initialise(int demux_id, int tschannel_id, int tpidfilter_id)
{
    f_demux_id = demux_id;
    f_tschannel_id = tschannel_id;
    f_tpidfilter_id = tpidfilter_id;
    return 0;
}

/*---------------------------------------------------------------------------*/

static int openWaitAndReadDemuxMpegSectionFilter(char *table_name, DemuxSectionfilter *dmxfiltParams, uint32_t pid, int buffer_size, int timeout_ms, uint8_t **pp_section_mem, unsigned int *psection_length)
{
    int rv;
    int ret = -1;
    struct pollfd fds[1];
    nfds_t s = 1;
    char driver_path[NDS_MAX_DEV_LENGTH];
    int sectfilter_driverFD = -1;
    int tpidfilter_driverFD = -1;

    *pp_section_mem = NULL;
    *psection_length = 0;

    printf("Zapper: open and configure demux%d devices for Section loading (PID=%d, Table=%s)...\n", f_demux_id, pid, table_name);

    sprintf(driver_path, "/dev/nds/demux%d/tpidfilter%d", f_demux_id, f_tpidfilter_id);
    tpidfilter_driverFD = open(driver_path, O_RDWR);
    if (tpidfilter_driverFD < 0)
    {
        printf("Zapper: *E*, demux/tpidfilter open() failed, errno = %d\n", errno);
    }
    else
    {
        rv = ioctl(tpidfilter_driverFD, DEMUX_ATTACH_TSCHANNEL, &f_tschannel_id);
        if(rv < 0)
        {
            printf("Zapper: *E*, DEMUX_ATTACH_TSCHANNEL ioctl() failed, errno = %d\n", errno);
        }

        rv = ioctl(tpidfilter_driverFD, DEMUX_TPIDFILTER_SET_TPID, &pid);
        if(rv < 0)
        {
            printf("Zapper: *E*, DEMUX_TPIDFILTER_SET_TPID ioctl() failed, errno = %d\n", errno);
        }

        sprintf(driver_path, "/dev/nds/demux%d/sectionfilter", f_demux_id);
        sectfilter_driverFD = open(driver_path, O_RDWR);
        if (sectfilter_driverFD < 0)
        {
            printf("Zapper: *E*, demux/sectionfilter open() failed, errno = %d\n", errno);
        }
        else
        {
            rv = ioctl(sectfilter_driverFD, DEMUX_SET_BUFFER_SIZE, &buffer_size);
            if(rv < 0)
            {
                printf("Zapper: *E*, DEMUX_SET_BUFFER_SIZE ioctl() failed, errno = %d\n", errno);
            }

            rv = ioctl(sectfilter_driverFD, DEMUX_ATTACH_TPIDFILTER, &f_tpidfilter_id);
            if(rv < 0)
            {
                printf("Zapper: *E*, DEMUX_ATTACH_TPIDFILTER ioctl() failed, errno = %d\n", errno);
            }

            rv = ioctl(sectfilter_driverFD, DEMUX_SECTIONFILTER_SET_FILTER, dmxfiltParams);
            if(rv < 0)
            {
                printf("Zapper: *E*, DEMUX_SECTIONFILTER_SET_FILTER ioctl() failed, errno = %d\n", errno);
            }

            rv = ioctl(sectfilter_driverFD, DEMUX_START);
            if(rv < 0)
            {
                printf("Zapper: *E*, DEMUX_START ioctl() failed, errno = %d\n", errno);
            }

            fds[0].fd = sectfilter_driverFD;
            fds[0].events = POLLIN;
            fds[0].revents = 0;

            rv = poll(fds, s, timeout_ms);
            if (rv > 0)
            {
                uint8_t tmp_buff[MIN_SECTION_SIZE];
                unsigned int section_length;
                uint8_t *p_section_mem;

                rv = read(sectfilter_driverFD, &tmp_buff[0], MIN_SECTION_SIZE);
                if (rv > 0)
                {
                    section_length = (((tmp_buff[1] & 0x0f) * 256) + tmp_buff[2]);

                    p_section_mem = (uint8_t *)malloc(section_length + MIN_SECTION_SIZE);
                    if (p_section_mem)
                    {
                        memcpy(p_section_mem, tmp_buff, MIN_SECTION_SIZE);
                        rv = read(sectfilter_driverFD, &p_section_mem[MIN_SECTION_SIZE], section_length);
                        if (rv > 0)
                        {
                            *psection_length = section_length;
                            *pp_section_mem = p_section_mem;

                            /* NB: Caller must free p_section_mem */
                            ret = 0;
                        }
                        else
                        {
                            free(p_section_mem);
                        }
                    }
                }
            }

            rv = ioctl(sectfilter_driverFD, DEMUX_STOP);
            close(sectfilter_driverFD);
        }

        close(tpidfilter_driverFD);
    }

    return ret;
}

/*---------------------------------------------------------------------------*/

int DVB_newTransportStream()
{
    int rv;
    DemuxSectionfilter dmxfiltparams;
    unsigned int section_length;
    uint8_t *p_section_mem;
    int tpid;

    tpid = 0; /* PAT */
    dmxfiltparams.control = DEMUX_SECTIONFILTER_CONTROL_ONE_SHOT | DEMUX_SECTIONFILTER_CONTROL_CHECK_CRC;
    memset(dmxfiltparams.value, 0, sizeof(dmxfiltparams.value));
    memset(dmxfiltparams.mask , 0, sizeof(dmxfiltparams.mask ));
    memset(dmxfiltparams.mode , 0, sizeof(dmxfiltparams.mode ));
    dmxfiltparams.mask[0] = 0xFF;

    rv = openWaitAndReadDemuxMpegSectionFilter("PAT", &dmxfiltparams, tpid, 12*1024, 5000, &p_section_mem, &section_length);
    if (rv == 0)
    {
        parsePAT(p_section_mem, section_length);

        free(p_section_mem);
    }
    else
    {
        printf("Zapper: *E* failed to acquire PAT\n");
        return -1;
    }

    tpid = 20; /* TDT/TOT */
    dmxfiltparams.control = DEMUX_SECTIONFILTER_CONTROL_ONE_SHOT;
    memset(dmxfiltparams.value, 0, sizeof(dmxfiltparams.value));
    memset(dmxfiltparams.mask , 0, sizeof(dmxfiltparams.mask ));
    memset(dmxfiltparams.mode , 0, sizeof(dmxfiltparams.mode ));
    dmxfiltparams.value[0] = 0x70;
    dmxfiltparams.mask[0] = 0xFF;

    /* uncomment if TDT/TOT is needed
    rv = openWaitAndReadDemuxMpegSectionFilter("TDT/TOT", &dmxfiltparams, tpid, 12*1024, 5000, &p_section_mem, &section_length);
    if (rv == 0)
    {
        uint32_t current_time;

        parseTDTTOT(p_section_mem, section_length);

        current_time = getTimeFromStream();
        printf("Zapper: time from stream is %02d:%02d\n",
            (current_time/3600),
            ((current_time - ((current_time/3600)*3600))/60)
            );

        free(p_section_mem);
    }
    else
    {
        printf("Zapper: *E* failed to acquire TDT/TOT\n");
    }
    */

    tpid = 17; /* SDT */
    dmxfiltparams.control = DEMUX_SECTIONFILTER_CONTROL_ONE_SHOT | DEMUX_SECTIONFILTER_CONTROL_CHECK_CRC;
    memset(dmxfiltparams.value, 0, sizeof(dmxfiltparams.value));
    memset(dmxfiltparams.mask , 0, sizeof(dmxfiltparams.mask ));
    memset(dmxfiltparams.mode , 0, sizeof(dmxfiltparams.mode ));
    dmxfiltparams.value[0] = 0x42;
    dmxfiltparams.mask[0] = 0xFF;

    rv = openWaitAndReadDemuxMpegSectionFilter("SDT", &dmxfiltparams, tpid, 12*1024, 5000, &p_section_mem, &section_length);
    if (rv == 0)
    {
        parseSDT(p_section_mem, section_length);

        free(p_section_mem);
    }
    else
    {
        printf("Zapper: *E* failed to acquire SDT\n");
        return -1;
    }

    return 0;
}

/*---------------------------------------------------------------------------*/

int DVB_getServicePIDs(int idx, unsigned int *video_pid, unsigned int * video_type, unsigned int *audio_pid, unsigned int * audio_type, unsigned int *pcr_pid)
{
    int rv;
    DemuxSectionfilter dmxfiltparams;
    unsigned int section_length;
    uint8_t *p_section_mem;
    int tpid;

    tpid = getPMTPidForService(idx); /* PMT */
    dmxfiltparams.control = DEMUX_SECTIONFILTER_CONTROL_ONE_SHOT | DEMUX_SECTIONFILTER_CONTROL_CHECK_CRC;
    memset(dmxfiltparams.value, 0, sizeof(dmxfiltparams.value));
    memset(dmxfiltparams.mask , 0, sizeof(dmxfiltparams.mask ));
    memset(dmxfiltparams.mode , 0, sizeof(dmxfiltparams.mode ));
    dmxfiltparams.value[0] = 0x02;
    dmxfiltparams.mask[0] = 0xFF;

    rv = openWaitAndReadDemuxMpegSectionFilter("PMT", &dmxfiltparams, tpid, 12*1024, 5000, &p_section_mem, &section_length);
    if (rv == 0)
    {
        parsePMT(p_section_mem, section_length);

        free(p_section_mem);
    }
    else
    {
        printf("Zapper: *E* failed to acquire PMT\n");
        return -1;
    }

    *video_pid = getPIDForStreamType(0x02);                 /*// ISO/IEC 13818-2 video or ISO/IEC 11172-2 constrained parameter video stream*/
    if (*video_pid != 0)
    {
        *video_type = VIDEO_DECODER_ENCODED_FORMAT_MPEG2;
    }
    else
    {
        *video_pid = getPIDForStreamType(0x01);             /*// ISO/IEC 11172-2 video*/
        if (*video_pid != 0)
        {
            *video_type = VIDEO_DECODER_ENCODED_FORMAT_MPEG2;
        }
        else
        {
            *video_pid = getPIDForStreamType(0x1b);         /*// AVC video stream as defined in ITU-T Rec. H.264 | ISO/IEC 14496-10 Video*/
            if (*video_pid != 0)
            {
                *video_type = VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC;
            }
        }
    }

    *audio_pid = getPIDForStreamType(0x03);                 /*// ISO/IEC 11172-2 audio*/
    if (*audio_pid != 0)
    {
        *audio_type = AUDIO_DECODER_ENCODED_MPEG;
    }
    else
    {
        *audio_pid = getPIDForStreamType(0x04);             /*// ISO/IEC 13818-3 audio*/
        if (*audio_pid != 0)
        {
            *audio_type = AUDIO_DECODER_ENCODED_MPEG;
        }
        else
        {
            *audio_pid = getPIDForStreamType(0x06);         /*// ISO/IEC 13818-3 PES private = AC3*/
            if (*audio_pid != 0)
            {
                *audio_type = AUDIO_DECODER_ENCODED_AC3;
            }
/*//          else*/
/*//          {*/
/*//              *audio_pid = getPIDForStreamType(0x11);     // ISO/IEC 14496-3 Audio with the LATM transport syntax as defined in ISO/IEC 14496-3 / AMD 1*/
/*//              if (*audio_pid != 0)*/
/*//              {*/
/*//                  *audio_type = AUDIO_DECODER_ENCODED_MPEG4_AAC;*/
/*//              }*/
/*//          }*/
        }
    }

    *pcr_pid = PCR_PID;

    return 0;
}

/*---------------------------------------------------------------------------*/

char *DVB_getServiceName(int service_idx)
{
    return program_name[service_idx];
}
