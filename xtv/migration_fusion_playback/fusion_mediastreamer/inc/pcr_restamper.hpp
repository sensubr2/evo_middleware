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


#ifndef PCR_RESTAMPER_HPP
#define PCR_RESTAMPER_HPP

/*****************************************************************************\
 \Include files
 \*****************************************************************************/

/* system include files */

/* project include files */
#include "ts.hpp"





/*****************************************************************************\
\Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Class Definitions
\*****************************************************************************/

#ifdef ENABLE_FASTFILL_RESTAMP_VQE

namespace MSCPP
{
/** 
  * @brief MS_PCR_RESTAMPER class - to change/nullify PCR packets
  */
class MS_PCR_RESTAMPER
{
public:

    /** 
     * @brief Ctor
     */
    MS_PCR_RESTAMPER();

    /** 
     * @brief save the VQE fastfill burst info, received from fastfill start event
     * 
     * @param fill_total_time - total playing time of the video sent in the burst
     * @param excess_bandwidth_factor - percentage of bitrage increase
     * @param old_first_pcr64 - first original PCR in the burst
     * 
     * @temporal synchronous, immediate
     */
    void      SetFastfillParams(_in_ uint32_t fill_total_time,
				_in_ uint32_t excess_bandwidth_factor,
				_in_ XI64 *old_first_pcr64);

    /** 
     * @brief reset all members to the init values
     */
    void      Reset();

    /** 
     * @brief check if the fastfill parameters are set
     * @return true if set
     * @temporal synchronous, immediate
     */
    bool      IsSet() const;

    /** 
     * @brief Go over the given TS data, search and restamp the PCR packets
     * @param p_data - data to restamp in-place
     * @param data_size - saize of the data in bytes
     * 
     * @return MS_STATUS_OK, if succeed
     * @temporal synchronous, long 
     */
    MS_STATUS ProcessData(_in_out_ char *p_data, _in_ XULONG data_size);

    /** 
     * @brief Check if the restamping done
     * @return true if done
     * @temporal synchronous, immediate
     */
    bool      IsFastfillDone() const;
    
    /** 
     * @brief return the most significant 32 bits of given PCR
     * @param p_pcr64 - 33 bit PCR value
     */
    static uint32_t ToPcr32(_in_ XI64 *p_pcr64);

private:
    /* At the beginning of the fastfill burst - 
       calculate once and save the invariants of the formula */
    void      CalculateInvariantsInFormula();

    /* process one TS packet */
    MS_STATUS ProcessTsPacket(_in_out_ char *p_ts_packet);

    /* save the pid of PMT packets */
    void      SavePmtPid(_in_ const char *p_ts_packet);

    /* save the pid of PCR packets */
    void      SavePcrPid(_in_ const char *p_ts_packet);

    /* TS packet is recognized as PCR - restamp it*/
    void      RestampPcrPacket(_in_out_ char *p_ts_packet);

    /* calculate the new PCR value from old one, using the formula */
    void      CalculateFastfillPcr64(XI64 *p_new_pcr64, const XI64 *p_old_pcr64);

    XI64           m_old_first_pcr64;
    XI64           m_fill_total_time64;
    XI64           m_excess_bandwidth_factor64; /* the e-factor percentage */
    XI64           m_whole_plus_excess_factor64; /* 100 + e-factor percentage */
    XI64           m_formula_invariant_part;
    XI64           m_last_fastfill_pcr64;  /* any PCR later means end of the burst */

    unsigned short m_pmt_pid;
    unsigned short m_pcr_pid;
    bool           m_is_fastfill_done;
};

} /* namespace MSCPP */

#else /* ENABLE_FASTFILL_RESTAMP_VQE not defined */

/* stub type: */
typedef void *MS_PCR_RESTAMPER;

#endif /* ENABLE_FASTFILL_RESTAMP_VQE */


#endif /* PCR_RESTAMPER_HPP */
