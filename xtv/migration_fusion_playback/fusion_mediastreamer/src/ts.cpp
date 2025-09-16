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

/** @addtogroup ts ts
 * @{
 */
/**
 * 
 * @file   ts.cpp
 * @author Uri Faynberg
 * @date   Sun Jun 16 15:23:40 2013
 * 
 * @brief  data structures related MPEG Transport Stream
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/ts.mdl"> Link to FSM diagram </a> \endhtmlonly
 */
/***************************************************************************** \ */


#include <string.h>  /* for memset */

#include "ts.hpp"

extern "C"
{
#include "ms_xdebug.h"
} // extern "C"

using namespace MSCPP;

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_NET_TAG_HEADER_FILE_ID, "TS");




/*===========================================================================*/

/*@note initialization list for all members was expected.
        however, since the initialization should be in definished order which changes according
        to the endianess, I have initialized only the sync byte in the initialization list. 
*/
MS_TS_HEADER::MS_TS_HEADER()
{
    m_data.m_sync_byte                    = 0x47;
    m_data.m_PID_A		          = 0x8; 
    m_data.m_transport_priority	          = 1;
    m_data.m_payload_start_indicator      = 0; 
    m_data.m_transport_error_indicator    = 0; 
    m_data.m_PID_B		          = 0x2; 
    m_data.m_continuity_counter	          = 1; 
    m_data.m_adaption_field_control       = 0; 
    m_data.m_transport_scrambling_control = 0; 

}

/*===========================================================================*/
MS_TS_HEADER::MS_TS_HEADER(const char *p_raw_data)
{
    /* copy the data as is */
    memcpy(&m_data, p_raw_data, 4);
}


/*===========================================================================*/
unsigned int MS_TS_HEADER::GetPid() const
{
    /* calculate Program ID from the fields of the header */
    return CalculatePid(m_data.m_PID_A, m_data.m_PID_B);
}

/*===========================================================================*/
void MS_TS_HEADER::SetPid(unsigned int new_pid)
{
    m_data.m_PID_A = (new_pid >> 8) & 0x1F; /* set high 5 bits */
    m_data.m_PID_B = new_pid & 0xFF;        /* set low 8 bits */
}

/*===========================================================================*/
unsigned char MS_TS_HEADER::GetPayloadStartIndicator() const
{
    /* find the payload start indicator field */
    return m_data.m_payload_start_indicator;
}

/*===========================================================================*/
bool MS_TS_HEADER::IsAdaptationFieldPresent() const
{
    unsigned char adapt_field_mask = GetAdaptionFieldControl();
    return (0 != (TS_HEADER::E_ADAPTATION_FIELD_PRESENT & adapt_field_mask));
}


/*===========================================================================*/
unsigned char MS_TS_HEADER::GetAdaptionFieldControl() const
{
    return m_data.m_adaption_field_control;
}

/*===========================================================================*/
void MS_TS_HEADER::Print() const
{
    XDEBUG_DEFINE_FUNC_INFO("Print");

    XDEBUG_TRACE1_0("------------------TS HEADER --------------- ");
    XDEBUG_TRACE1_1("sync byte                   : %#d",m_data.m_sync_byte); 
    XDEBUG_TRACE1_1("transport_error_indicator   : %d",(int)m_data.m_transport_error_indicator); 
    XDEBUG_TRACE1_1("payload_start_indicator     : %d",(int)m_data.m_payload_start_indicator); 
    XDEBUG_TRACE1_1("m_transport_priority        : %d",(int)m_data.m_transport_priority); 
    XDEBUG_TRACE1_1("PID                         : %#d", GetPid()); 
    XDEBUG_TRACE1_1("continuity_counter          : %d",(int)m_data.m_continuity_counter); 
    XDEBUG_TRACE1_1("transport_scrambling_control: %d",(int)m_data.m_transport_scrambling_control); 
    XDEBUG_TRACE1_1("transport_error_indicator   : %d",(int)m_data.m_adaption_field_control); 
    XDEBUG_TRACE1_0("-------------------------------------------"); 
}


/*===========================================================================*/
unsigned int MS_TS_HEADER::CalculatePid(const unsigned char &high_pid, 
                                        const unsigned char &low_pid)
{
    unsigned int temp_high_pid = (unsigned int) high_pid; /* cast uchar to uint to avoid confusion when shifting */
    unsigned int temp_low_pid  = (unsigned int) low_pid;
    return  (((temp_high_pid << 8) & 0xFF00)) | (temp_low_pid);  
}


/*===========================================================================*/
bool MSCPP::IsEcmTableId(const char *p_payload_data)
{
    /* table_id is 0x80 or 0x81 --> ECM */
    return ((0xFE & p_payload_data[1]) == 0x80);
}



/*===========================================================================*/
MS_TS_ADAPT_FIELD_FLYWEIGHT::MS_TS_ADAPT_FIELD_FLYWEIGHT(char *p_ts_packet)
:m_p_data(p_ts_packet + MS_TS_HEADER::header_size)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_TS_ADAPT_FIELD_FLYWEIGHT");
    MS_ASSERT(sizeof(ADAPT_FIELD_HEADER) <= GetHeader()->adaptation_field_length);
}


/*===========================================================================*/
bool MS_TS_ADAPT_FIELD_FLYWEIGHT::IsPcrPresent() const
{
    return (bool)(GetHeader()->PCR_flag);
}

/*===========================================================================*/
uint32_t MS_TS_ADAPT_FIELD_FLYWEIGHT::GetPcr32() const
{
    uint32_t pcr = 0;
    if (IsPcrPresent())
    {
	const PCR_DESCRIPTOR *p_pcr_descr =
	    (const PCR_DESCRIPTOR *)(m_p_data + sizeof(ADAPT_FIELD_HEADER));

	pcr  = (uint32_t)p_pcr_descr->program_clock_reference_base_A0;
	pcr |= (uint32_t)p_pcr_descr->program_clock_reference_base_A1 << 8;
	pcr |= (uint32_t)p_pcr_descr->program_clock_reference_base_A2 << 16;
	pcr |= (uint32_t)p_pcr_descr->program_clock_reference_base_A3 << 24;
    }
    return pcr;
}

/*===========================================================================*/
void MS_TS_ADAPT_FIELD_FLYWEIGHT::SetPcr32(uint32_t new_pcr)
{
    if (IsPcrPresent())
    {
	PCR_DESCRIPTOR *p_pcr_descr =
	    (PCR_DESCRIPTOR *)(m_p_data + sizeof(ADAPT_FIELD_HEADER));

	p_pcr_descr->program_clock_reference_base_A0 =  new_pcr & 0xFF;
	p_pcr_descr->program_clock_reference_base_A1 = (new_pcr >> 8)  & 0xFF;
	p_pcr_descr->program_clock_reference_base_A2 = (new_pcr >> 16) & 0xFF;
	p_pcr_descr->program_clock_reference_base_A3 = (new_pcr >> 24) & 0xFF;
    }    
}

/*===========================================================================*/
void MS_TS_ADAPT_FIELD_FLYWEIGHT::GetPcr64(XI64 *p_value) const
{
    XI64Set(p_value, &ms_zero64);

    if (IsPcrPresent())
    {
	PCR_DESCRIPTOR *p_pcr_descr =
	    (PCR_DESCRIPTOR *)(m_p_data + sizeof(ADAPT_FIELD_HEADER));

	XLONG pcr_hi = p_pcr_descr->program_clock_reference_base_A3 >> 7;
	XULONG pcr_lo =
	    ((GetPcr32() & 0x7FFFFFFF) << 1)
	    + p_pcr_descr->program_clock_reference_base_B;

	XI64SetLong(p_value, pcr_hi, pcr_lo);
    }    
}

/*===========================================================================*/
void MS_TS_ADAPT_FIELD_FLYWEIGHT::SetPcr64(const XI64 *p_value)
{
    if (IsPcrPresent())
    {
	XLONG pcr_hi = MSUTILS::XI64Hi(p_value);
	XULONG pcr_lo = MSUTILS::XI64Low(p_value);

	PCR_DESCRIPTOR *p_pcr_descr =
	    (PCR_DESCRIPTOR *)(m_p_data + sizeof(ADAPT_FIELD_HEADER));

	uint32_t pcr_base_A = ((pcr_hi & 1) << 31) | (pcr_lo >> 1);
	SetPcr32(pcr_base_A);

	p_pcr_descr->program_clock_reference_base_B = pcr_lo & 1;
    }
}


/*===========================================================================*/
const MS_TS_ADAPT_FIELD_FLYWEIGHT::ADAPT_FIELD_HEADER *MS_TS_ADAPT_FIELD_FLYWEIGHT::GetHeader() const
{
    return (const ADAPT_FIELD_HEADER *)m_p_data;
}

/*===========================================================================*/
MS_TS_ADAPT_FIELD_FLYWEIGHT::ADAPT_FIELD_HEADER *MS_TS_ADAPT_FIELD_FLYWEIGHT::GetHeader()
{
    return (ADAPT_FIELD_HEADER *)m_p_data;
}




/*===========================================================================*/
MS_PAT_SECTION::MS_PAT_SECTION()
{
}


/*===========================================================================*/
bool MS_PAT_SECTION::Set(const char *p_data, size_t size)
{
    return m_raw_data.Set(p_data, size);
}

/*===========================================================================*/
void MS_PAT_SECTION::Reset()
{
    m_raw_data.Reset();
}

/*===========================================================================*/
size_t MS_PAT_SECTION::Size() const
{
    return m_raw_data.Size();
}

/*===========================================================================*/
size_t MS_PAT_SECTION::Capacity() const
{
    return m_raw_data.Capacity();
}


/*===========================================================================*/
bool MS_PAT_SECTION::Empty() const
{
    return m_raw_data.Empty();
}


/*===========================================================================*/
const char *MS_PAT_SECTION::Data() const
{
    return m_raw_data.Data();
}


/*===========================================================================*/
bool MS_PAT_SECTION::Append(const char *p_data, size_t size)
{
    return m_raw_data.Append(p_data, size);
}


/*===========================================================================*/
unsigned int MS_PAT_SECTION::GetPmtPid() const
{
    XDEBUG_DEFINE_FUNC_INFO("GetPmtPid");

    PAT_SECTION *p_pat = (PAT_SECTION *)Data();
    unsigned int res = ((unsigned int)p_pat->pmt_pid_a << 8) |  p_pat->pmt_pid_b;
    XDEBUG_TRACE1_3("p_pat->pmt_pid_a=%02x, p_pat->pmt_pid_b=%02x, res=%x",
		    p_pat->pmt_pid_a,
		    p_pat->pmt_pid_b,
		    res);
    return res;
//    return ((unsigned int)p_pat->pmt_pid_a << 8) |  p_pat->pmt_pid_b;
}


/*===========================================================================*/
MS_PMT_SECTION_FLYWEIGHT::MS_PMT_SECTION_FLYWEIGHT()
:m_p_data(NULL)
,m_data_size(0)
,m_p_pmt_header(NULL)
{}

/*===========================================================================*/
bool MS_PMT_SECTION_FLYWEIGHT::Set(char *p_data, size_t size)
{
    m_p_data = p_data;
    m_data_size = size;

    return Parse();
}

/*===========================================================================*/
void MS_PMT_SECTION_FLYWEIGHT::Reset()
{
    m_p_data = NULL;
    m_data_size = 0;
    m_p_pmt_header = NULL;
}

/*===========================================================================*/
size_t MS_PMT_SECTION_FLYWEIGHT::Size() const
{ 
    return m_data_size;
}


/*===========================================================================*/
const char *MS_PMT_SECTION_FLYWEIGHT::Data() const
{
    return m_p_data;
}

/*===========================================================================*/
bool MS_PMT_SECTION_FLYWEIGHT::IsValid() const
{
    /* a properly parsing sets the header pointer */
    return (NULL != m_p_pmt_header);
}

/*===========================================================================*/
unsigned short MS_PMT_SECTION_FLYWEIGHT::GetPcrPid() const
{
    return m_p_pmt_header->GetPcrPid();
}


/*===========================================================================*/
unsigned short MS_PMT_SECTION_FLYWEIGHT::PMT_SECTION_HEADER::GetPcrPid() const
{
    return (unsigned short)(((unsigned short)pcr_pid_a << 8) | pcr_pid_b);    
}


/*===========================================================================*/
bool MS_PMT_SECTION_FLYWEIGHT::Parse()
{
    bool ret = false;
    if (sizeof(PMT_SECTION_HEADER) <= m_data_size)
    {
        m_p_pmt_header = (PMT_SECTION_HEADER *)m_p_data;

        /* add further parsing here, if needed */
        ret = true;
    }
    return ret;
}

