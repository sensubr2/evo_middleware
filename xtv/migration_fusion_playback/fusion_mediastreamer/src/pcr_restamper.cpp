/*
   Copyright (c) NDS Limited 2013
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

/** @addtogroup PCR_RESTAMPER PULL_PSI_FILTER
 * @{
 */
/**
 *
 * @file   pcr_restamper.hpp
 * @author Uri Faynberg
 * @date   Sun Nov 24 16:20:00 2013
 *
 * @brief  PCR_RESTAMPER header file.
 The restamper is in charge of:
 1. Go over given TS packets, searching the PCR of given PID
 2. Remove/restamp the PCR value
 3. Or, alternatively, nullify PCR packet
 *
 *
 */



/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */

#include "pcr_restamper.hpp"

extern "C"
{
#include "ms_xdebug.h"
}

using namespace MSCPP;



/*****************************************************************************\
\Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PCR_RESTAMPER_FILE_ID, "PCR_RESTAMPER");

/*****************************************************************************\
\Constants
\*****************************************************************************/

/*****************************************************************************\
  \class static members
\*****************************************************************************/

/*===========================================================================*/
uint32_t MS_PCR_RESTAMPER::ToPcr32(_in_ XI64 *p_pcr64)
{
    /* combine the most 31 bits of XI64 low - with least 1 bit of the XI64 high
        _________________________________________________________________
       |                                |                                |
       |-------------------------------x|xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx-|
       |________________________________|________________________________|
       |            32                  |              32                |
     */
    return (MSUTILS::XI64Low(p_pcr64) >> 1) | ((MSUTILS::XI64Hi(p_pcr64) & 1) << 31);
}



/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
MS_PCR_RESTAMPER::MS_PCR_RESTAMPER()
{
    Reset();
}

/*===========================================================================*/
void MS_PCR_RESTAMPER::Reset()
{
    XI64Set(&m_old_first_pcr64, &ms_zero64);
    XI64Set(&m_fill_total_time64, &ms_zero64);
    XI64Set(&m_excess_bandwidth_factor64, &ms_zero64);
    XI64Set(&m_whole_plus_excess_factor64, &ms_zero64);
    XI64Set(&m_formula_invariant_part, &ms_zero64);
    XI64Set(&m_last_fastfill_pcr64, &ms_zero64);

    m_pmt_pid = 0;
    m_pcr_pid = 0;
    m_is_fastfill_done = false;
}



/*===========================================================================*/
void MS_PCR_RESTAMPER::SetFastfillParams(uint32_t fill_total_time,
					 uint32_t excess_bandwidth_factor,
					 XI64 *p_old_first_pcr64)
{
    XI64Set(&m_old_first_pcr64, p_old_first_pcr64);
    XI64SetLong(&m_fill_total_time64, 0, fill_total_time);
    XI64SetLong(&m_excess_bandwidth_factor64, 0, excess_bandwidth_factor);

    CalculateInvariantsInFormula();

    m_is_fastfill_done = false;
}

/*===========================================================================*/
void MS_PCR_RESTAMPER::CalculateInvariantsInFormula()
{
    XDEBUG_DEFINE_FUNC_INFO("CalculateInvariantsInFormula");
/*
  -------------- Calculation: --------------------------------------------------------
  new_pcr =  pcr + (fastfill_time * e /(1 + e)) * (1 -  (pcr - oldFirstPCR)/fastfill_time)
          =  pcr - ((pcr * e) / (1 + e)) + ((fastfill_time + oldFirstPCR) * e) / (1 + e)
          =  pcr - pcr_monomial + invariant_part

  , where pcr_monomial   = ((pcr * e) / (1 + e))
          invariant_part = ((fastfill_time + oldFirstPCR) * e) / (1 + e)
	                 = (last_pcr * e) / (1 + e)
	  last_pcr = fastfill_time + oldFirstPCR
          e   --  m_excess_bandwidth_factor
*/

    XI64 hundred64;
    XI64SetLong(&hundred64, 0, 100);

    /* calculate (1 + e) percentage */
    XI64Add(&m_whole_plus_excess_factor64, &hundred64, &m_excess_bandwidth_factor64);
    XDEBUG_TRACE2_4("m_excess_bandwidth_factor64=(%ld,%lu), m_whole_plus_excess_factor64=(%ld,%lu)",
		    MSUTILS::XI64Hi(&m_excess_bandwidth_factor64), MSUTILS::XI64Low(&m_excess_bandwidth_factor64),
		    MSUTILS::XI64Hi(&m_whole_plus_excess_factor64), MSUTILS::XI64Low(&m_whole_plus_excess_factor64));

    /* calculate ((fastfill_time + oldFirstPCR) * e) / (1 + e) */
    XI64Add(&m_last_fastfill_pcr64, &m_fill_total_time64, &m_old_first_pcr64);
    XDEBUG_TRACE2_6("m_old_first_pcr64=(%ld,%lu),pcr32=%x,  m_last_fastfill_pcr64=(%ld,%lu),pcr32=%x",
		    MSUTILS::XI64Hi(&m_old_first_pcr64), MSUTILS::XI64Low(&m_old_first_pcr64), ToPcr32(&m_old_first_pcr64),
		    MSUTILS::XI64Hi(&m_last_fastfill_pcr64), MSUTILS::XI64Low(&m_last_fastfill_pcr64), ToPcr32(&m_last_fastfill_pcr64));

    /* calculate last_pcr64 * e */
    XI64Mul(&m_formula_invariant_part, &m_last_fastfill_pcr64, &m_excess_bandwidth_factor64);
    XDEBUG_TRACE2_3("last_pcr64 * e =(%ld,%lu),pcr32=%x",
		    MSUTILS::XI64Hi(&m_formula_invariant_part), MSUTILS::XI64Low(&m_formula_invariant_part), ToPcr32(&m_formula_invariant_part));

    /* calculate the invariant part: last_pcr64 * e / (1 + e)*/
    XI64Div(&m_formula_invariant_part, &m_formula_invariant_part, &m_whole_plus_excess_factor64);
    XDEBUG_TRACE2_3("last_pcr64 * e / (1 + e) = m_formula_invariant_part = (%ld,%lu),pcr32=%x",
		    MSUTILS::XI64Hi(&m_formula_invariant_part), MSUTILS::XI64Low(&m_formula_invariant_part), ToPcr32(&m_formula_invariant_part));

}

/*===========================================================================*/
bool MS_PCR_RESTAMPER::IsSet() const
{
    return (XTRUE != XI64Equal0(&m_fill_total_time64));
}

/*===========================================================================*/
MS_STATUS MS_PCR_RESTAMPER::ProcessData(_in_out_ char *p_data, _in_ XULONG data_size)
{
    XDEBUG_DEFINE_FUNC_INFO("ProcessData");
    MS_STATUS ms_status = MS_STATUS_ERROR;
    size_t packets_total = data_size / MPEG_PACKET_SIZE;
    char *p_packet = p_data;
    size_t packet_index = 0;

    XDEBUG_TRACE2_2("p_data = %p, data_size = %d", p_data, data_size);
    MS_ASSERT((data_size % MPEG_PACKET_SIZE) == 0);

    /*
    MSUTILS::PrintPacket("beginning data to restamp",
			 p_data,
			 MIN(MPEG_PACKET_SIZE, data_size));
    */

    for (packet_index = 0;
	 ((!m_is_fastfill_done) && (packet_index < packets_total));
	 ++packet_index)
    {
	/* check each packet the data */
	ms_status = ProcessTsPacket(p_packet);
	XERR_GO(MS_STATUS_OK == ms_status);
	p_packet += MPEG_PACKET_SIZE;
    }

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
MS_STATUS MS_PCR_RESTAMPER::ProcessTsPacket(_in_out_ char *p_ts_packet)
{
    MS_TS_HEADER ts_header(p_ts_packet);
    const XULONG pid = ts_header.GetPid();

    if (pid == 0) /* it's PAT */
    {
	SavePmtPid(p_ts_packet);
    }
    else if ((pid == m_pmt_pid)) /* it's PMT */
    {
	SavePcrPid(p_ts_packet);
    }
    else if(pid == m_pcr_pid) /* it's PCR */
    {
	RestampPcrPacket(p_ts_packet);
    }

    return MS_STATUS_OK;
}

/*===========================================================================*/
void MS_PCR_RESTAMPER::SavePmtPid(_in_ const char *p_ts_packet)
{
    XDEBUG_DEFINE_FUNC_INFO("SavePmtPid");
    MS_PAT_SECTION pat;

    /* scrape the header off: */
    const char *p_data = p_ts_packet + MS_TS_HEADER::header_size;
    size_t ts_data_size = MPEG_PACKET_SIZE - MS_TS_HEADER::header_size;

    /* copy the PAT data */
    pat.Set(p_data, ts_data_size);

    /* save the PMT pid */
    m_pmt_pid = pat.GetPmtPid();
    XDEBUG_TRACE1_1("m_pmt_pid=%x", m_pmt_pid);
}

/*===========================================================================*/
void MS_PCR_RESTAMPER::SavePcrPid(_in_ const char *p_ts_packet)
{
    XDEBUG_DEFINE_FUNC_INFO("SavePcrPid");
    MS_PMT_SECTION_FLYWEIGHT pmt;

    /* @todo inherit MS_PMT_SECTION from flyweight to copy the const data */
    /* hack the const, scrape the header off: */
    char *p_data = (char *)p_ts_packet + MS_TS_HEADER::header_size;
    size_t ts_data_size = MPEG_PACKET_SIZE - MS_TS_HEADER::header_size;

    /* point to the PMT, don't copy */
    pmt.Set(p_data, ts_data_size);

    /* save the PCR pid */
    m_pcr_pid = pmt.GetPcrPid();
    XDEBUG_TRACE2_1("m_pcr_pid=%x", m_pcr_pid);
}

/*===========================================================================*/
void MS_PCR_RESTAMPER::RestampPcrPacket(_in_out_ char *p_ts_packet)
{
    XDEBUG_DEFINE_FUNC_INFO("RestampPcrPacket");

    MS_TS_HEADER ts_header(p_ts_packet);

    //MSUTILS::PrintPacket("PCR packet:", p_ts_packet, 16);

    /* check if PCR can be found */
    if (ts_header.IsAdaptationFieldPresent())
    {
	/* point to the original data, to change it, using fliweight object */
	MS_TS_ADAPT_FIELD_FLYWEIGHT adapt_field(p_ts_packet);

	/* adaptation field may contain no PCR field */
	if (adapt_field.IsPcrPresent())
	{
	    XI64 old_pcr64;
	    XI64 new_pcr64;

	    adapt_field.GetPcr64(&old_pcr64);

	    /* check if we done with restamping, i.e. the PCR is out of the fast fill scope */
	    if (XI64GR(&old_pcr64, &m_last_fastfill_pcr64))
	    {
		XDEBUG_TRACE1_3("old PCR=(%ld,%lu), pcr32=0x%lx extends fast fill time, restamping done",
				MSUTILS::XI64Hi(&old_pcr64), MSUTILS::XI64Low(&old_pcr64), ToPcr32(&old_pcr64));

		m_is_fastfill_done = true;
		MS_GOTO_EXIT_POINT;
	    }

	    /* restamping needed, calculate the new PCR */
	    CalculateFastfillPcr64(&new_pcr64, &old_pcr64);

	    /* save the new PCR in pointed data */
	    adapt_field.SetPcr64(&new_pcr64);
	    XDEBUG_TRACE1_6("restamped: old PCR=(%ld,%lu), pcr32=0x%lx, ---> new PCR=(%ld,%lu), pcr32=0x%lx",
			    MSUTILS::XI64Hi(&old_pcr64), MSUTILS::XI64Low(&old_pcr64), ToPcr32(&old_pcr64),
			    MSUTILS::XI64Hi(&new_pcr64), MSUTILS::XI64Low(&new_pcr64), adapt_field.GetPcr32());
	}
    }

XDEBUG_EXIT_POINT:
    return;
}

void MS_PCR_RESTAMPER::CalculateFastfillPcr64(XI64 *p_new_pcr64, const XI64 *p_old_pcr64)
{
    XDEBUG_DEFINE_FUNC_INFO("CalculateFastfillPcr64");
/*
  -------------------------- Calculation: ---------------------------------------------
  new_pcr =  pcr + (fastfill_time * e /(1 + e)) * (1 -  (pcr - oldFirstPCR)/fastfill_time)
          =  pcr - ((pcr * e) / (1 + e)) + ((fastfill_time + oldFirstPCR) * e) / (1 + e)
          =  pcr - pcr_monomial + invariant_part

  , where pcr_monomial   = ((pcr * e) / (1 + e))
          invariant_part = ((fastfill_time + oldFirstPCR) * e) / (1 + e)
	  invariant_part = (last_pcr * e) / (1 + e)
	  last_pcr = fastfill_time + oldFirstPCR
          e   --  m_excess_bandwidth_factor
*/

    XI64 pcr_monomial64; /* ((pcr * e) / (1 + e)) */

    /* calculate the pcr_monomial: */
    XI64Mul(&pcr_monomial64, p_old_pcr64, &m_excess_bandwidth_factor64);
    XDEBUG_TRACE2_3("p_old_pcr64 * e =(%ld,%lu),pcr32=%x",
		    MSUTILS::XI64Hi(&pcr_monomial64), MSUTILS::XI64Low(&pcr_monomial64), ToPcr32(&pcr_monomial64));

    XI64Div(&pcr_monomial64, &pcr_monomial64, &m_whole_plus_excess_factor64);
    XDEBUG_TRACE2_3("p_old_pcr64 * e / (1 + e)=(%ld,%lu),pcr32=%x",
		    MSUTILS::XI64Hi(&pcr_monomial64), MSUTILS::XI64Low(&pcr_monomial64), ToPcr32(&pcr_monomial64));

    /* add the parts of polynomial: */
    XI64Sub(p_new_pcr64, p_old_pcr64, &pcr_monomial64);
    XDEBUG_TRACE2_3("pcr - pcr_monomial =(%ld,%lu),pcr32=%x",
		    MSUTILS::XI64Hi(p_new_pcr64), MSUTILS::XI64Low(p_new_pcr64), ToPcr32(p_new_pcr64));

    XI64Add(p_new_pcr64, p_new_pcr64, &m_formula_invariant_part);
    XDEBUG_TRACE2_3("p_new_pcr64=(%ld,%lu),pcr32=%x",
		    MSUTILS::XI64Hi(p_new_pcr64), MSUTILS::XI64Low(p_new_pcr64), ToPcr32(p_new_pcr64));
}


/*===========================================================================*/
bool MS_PCR_RESTAMPER::IsFastfillDone() const
{
    return m_is_fastfill_done;
}

