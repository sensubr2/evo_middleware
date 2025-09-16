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
 * @file   ts.hpp
 * @author Uri Faynberg
 * @date   Sun Jun 16 15:43:44 2013
 * 
 * @brief  
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/ts.mdl"> Link to FSM diagram </a> \endhtmlonly
 */
/***************************************************************************** \ */

#ifndef _MS_TS_HPP_
#define _MS_TS_HPP_

/*****************************************************************************	\
  	\Include files
\*****************************************************************************/

#ifdef __cplusplus
extern "C" 
{
#endif

#include <stdint.h>
#include "ms_types.h"

#ifdef __cplusplus
}
#endif

#include "ms_templates.hpp"

#ifdef __cplusplus

namespace MSCPP
{

/* TS_HEADER should be used as const 
    except for its continuity counter */
class MS_TS_HEADER  
{
public:
    
    static const size_t header_size = 4;
    
    
    /** 
     * @brief Ctor of TS header class
     * 
     * @temporal synchronous/asynchronous 
     */
    MS_TS_HEADER(); 
    
    /** 
     * @brief Ctor to assign the object from a buffer
     * @param p_raw_data - buffer to copy
     * 
     * @temporal synchronous, immediate
     */
    explicit MS_TS_HEADER(const char *p_raw_data);
    
    
    /** 
     * @brief Calculates the Program ID of the TS packet header
     * @return PID value
     * 
     * @temporal synchronous, immediate
     */
    unsigned int  GetPid() const;
    
    /** 
     * @brief Sets the Program ID of the TS packet header
     * @return PID value
     * 
     * @temporal synchronous, immediate
     */
    void SetPid(unsigned int new_pid);
    
    
    /** 
     * @brief Return the payload start indicator field value
     * @return field value
     * 
     * @temporal synchronous, immediate
     */
    unsigned char GetPayloadStartIndicator() const;


    /** 
     * @brief Check if adaptation field is present in the packet
     * @return true if the field present
     * 
     * @temporal synchronous, immediate
     */
    bool IsAdaptationFieldPresent() const;
    
    /** 
     * @brief Print the formatted header
     * @temporal synchronous, long
     */
    void                 Print() const;
    
    /** 
     * @brief Utility function to print TS header. retrieve the pids 
     * 
     * @param high_pid high part of the PID (5 bits) 
     * @param low_pid  low part of the PID (8 bits) 
     * 
     * @return pid in int format
     * 
     * @temporal synchronous, immediate/long 
     */
    static unsigned int CalculatePid(const unsigned char &high_pid, 
				     const unsigned char &low_pid); 
    
    
private:
   
    struct TS_HEADER
    {
	/* field control mask is combination of the two: */
	enum ADAPTATION_FIELD_CONTROL
	{
	    E_PAYLOAD_PRESENT          = 0x1,
	    E_ADAPTATION_FIELD_PRESENT = 0x2,
	};

	/* 0x47 always.*/
	uint8_t m_sync_byte ;
	
#if defined(MS_LITTLE_ENDIAN)
	unsigned char 		m_PID_A:5;
	unsigned char 		m_transport_priority:1;
	unsigned char 		m_payload_start_indicator:1;
	unsigned char 		m_transport_error_indicator:1;
#elif defined(MS_BIG_ENDIAN)
	unsigned char 		m_transport_error_indicator:1;
	unsigned char 		m_payload_start_indicator:1;
	unsigned char 		m_transport_priority:1;
	unsigned char 		m_PID_A:5;
#endif
	unsigned char 		m_PID_B ;
#if defined(MS_LITTLE_ENDIAN)
	mutable unsigned char 	m_continuity_counter:4;
	unsigned char 		m_adaption_field_control:2;
	unsigned char 		m_transport_scrambling_control:2;
#elif defined (MS_BIG_ENDIAN)
	unsigned char 		m_transport_scrambling_control:2;
	unsigned char 		m_adaption_field_control:2;
	mutable unsigned char 	m_continuity_counter:4;  
#endif
    };
    

    /* Ensure that the TS_HEADER won't contain vtable:
     *  We want to be sure that the object contains data only
     */
    struct _PREVENT_VIRTUAL
    {
	union _prevent_virtual
	{ MS_TS_HEADER::TS_HEADER th; };
    };

    /** 
     * @brief return the mask of adaptation fields
     * @pre 
     * @return the adapt. fields mask
     * @temporal synchronous, immediate
     */
    unsigned char GetAdaptionFieldControl() const;

    
    /*************** Data members ********************/
    MS_TS_HEADER::TS_HEADER m_data;
    
} ; /* end of MS_TS_HEADER*/


/*
  MS_TS_ADAPT_FIELD_FLYWEIGHT class
   "flyweight" - just points to given binary data without copying it,
   and parses the fields

   Adaptation field - part of TS packet which can contain PCR
*/
class MS_TS_ADAPT_FIELD_FLYWEIGHT
{
public:


    /** 
     * @brief constructor
     * @pre 
     * @param p_ts_packet - TS packet to point on
     * @temporal synchronous/asynchronous, immediate/long 
     */
    MS_TS_ADAPT_FIELD_FLYWEIGHT(_in_ char *p_ts_packet);


    /** 
     * @brief Check if the PCR field present in the adaptation field
     * @return true if present
     * @temporal synchronous, immediate
     */
    bool IsPcrPresent() const;

    /** 
     * @brief get the 32 bit value of PCR (without the 33th LSB)
     * @return value
     * @temporal synchronous, immediate
     * @sa 
     */
    uint32_t GetPcr32() const;

    /** 
     * @brief Set the 32 bit value of PCR (without the 33th LSB)
     * @param new_pcr - value to set
     * @temporal synchronous, immediate
     */
    void     SetPcr32(_in_ uint32_t new_pcr);

    /** 
     * @brief get the full 33 bit PCR value as XI64
     * @param p_value - XI64 to set
     * @temporal synchronous/asynchronous, immediate/long 
     * @sa 
     */
    void GetPcr64(_out_ XI64 *p_value) const;

    /** 
     * @brief Set the full 33 bit PCR field from XI64
     * @param p_value - value to set
     * @temporal synchronous, immediate
     * @sa 
     */
    void SetPcr64(_in_ const XI64 *p_value);

private:
    struct ADAPT_FIELD_HEADER;

    /* point to the data as a const header */
    const ADAPT_FIELD_HEADER *GetHeader() const;

    /* point to the data as a header */
    ADAPT_FIELD_HEADER       *GetHeader();

    /* struct of the header as it appears in the packet*/
    struct ADAPT_FIELD_HEADER
    {
	unsigned char adaptation_field_length;
#if defined(MS_LITTLE_ENDIAN)
	unsigned char adaptation_field_extension_flag:1;
	unsigned char transport_private_data_flag:1;
	unsigned char splicing_point_flag:1;
	unsigned char OPCR_flag:1;
	unsigned char PCR_flag:1;
	unsigned char es_priority_indicator:1;
	unsigned char random_access_indicator:1;
	unsigned char discontinuity_indicator:1;
#elif defined (MS_BIG_ENDIAN)
	unsigned char discontinuity_indicator:1;
	unsigned char random_access_indicator:1;
	unsigned char es_priority_indicator:1;
	unsigned char PCR_flag:1;
	unsigned char OPCR_flag:1;
	unsigned char splicing_point_flag:1;
	unsigned char transport_private_data_flag:1;
	unsigned char adaptation_field_extension_flag:1;
#endif
    };

    struct PCR_DESCRIPTOR
    {
	/* big-endian 33 bit */
	unsigned char program_clock_reference_base_A3;
	unsigned char program_clock_reference_base_A2;
	unsigned char program_clock_reference_base_A1;
	unsigned char program_clock_reference_base_A0;

#if defined(MS_BIG_ENDIAN)
	unsigned char program_clock_reference_base_B:1;
	unsigned char reserved:6;
	unsigned char program_clock_reference_extension_A:1;
#elif defined (MS_LITTLE_ENDIAN)
	unsigned char program_clock_reference_extension_A:1;
	unsigned char reserved:6;
	unsigned char program_clock_reference_base_B:1;
#endif
	unsigned char program_clock_reference_extension_B;
    };


    char               *m_p_data; /* pointer to the data as is */
};



class MS_PAT_SECTION
{
public:

    /** 
     * @brief Ctor
     * 
     * @temporal synchronous, immediate
     */
    MS_PAT_SECTION();

    /** 
     * @brief replace the buffer content with new data
     * 
     * @param p_data - new data
     * @param size   - new data size
     * 
     * @return - false if no room, true otherwise
     * @temporal synchronous, immediate
     */
    bool Set(const char *p_data, size_t size);


    /** 
     * @brief Resets the buffer
     * 
     * @temporal synchronous, immediate
     */
    void Reset();


    /** 
     * @brief Checks the actual data size
     * @return data size in the buffer
     * @temporal synchronous, immediate
     * @sa 
     */
    size_t Size() const;


    /** 
     * @brief Max bytes the object can contain
     * @return max bytes
     * 
     * @temporal synchronous, immediate
     */
    size_t Capacity() const;


    /** 
     * @brief check if the buffer contains no data
     * @return true if empty
     * 
     * @temporal synchronous, immediate
     * @sa 
     */
    bool Empty() const;

    
    /** 
     * @brief Get pointer to the buffer
     * @return address of the first byte in buffer
     * 
     * @temporal synchronous, immediate 
     * @sa 
     */
    const char *Data() const;

    /** 
     * @brief Append given data to the end of existing data in the buffer
     * @param p_data - new data
     * @param size   - new data size
     * 
     * @return true if there's enough room to append, false otherwise
     *          Note - if no enough room - data discarded
     * @temporal synchronous/asynchronous, immediate/long 
     * @sa 
     */
    bool Append(const char *p_data, size_t size);

 
    /** 
     * @brief Calculates the Program ID of the PMT in section
     * @return PID value
     * 
     * @temporal synchronous, immediate
     */
    unsigned int  GetPmtPid() const;
    
    
private:

    static const size_t pat_max_size = MPEG_PACKET_SIZE;

    /* no need to take care about ENDIAN, the c file serializes this data to avoid ENDIANS problems */
    struct PAT_SECTION
    {
	unsigned char       pointer_field:8; /* Present if payload_unit_start_indicator bit is set in the TS header bytes. 
						Gives the number of bytes from the end of this field to the start of payload data. */
	unsigned char       table_id:8; /* for PAT always 0x00 */

#ifdef MS_LITTLE_ENDIAN
	unsigned char       section_length_a:4; /* Informs how many programs are listed below by specifying the number of bytes of this section, 
						starting immediately following this field and including the CRC. First two bits must be zero.  */
	unsigned char       reserved1:2; /* Always set to binary '11' */
	unsigned char       zero:1; /* Always 0 for PAT */
	unsigned char       section_syntax_indicator:1; /* Always 1 for PAT  */
#else
	unsigned char       section_syntax_indicator:1; /* Always 1 for PAT  */
	unsigned char       zero:1; /* Always 0 for PAT */
	unsigned char       reserved1:2; /* Always set to binary '11' */
	/* @todo consider merging these 2 into 1 using int or XULONG and everywhere else*/
	unsigned char       section_length_a:4; /* Informs how many programs are listed below by specifying the number of bytes of this section, 
						starting immediately following this field and including the CRC. First two bits must be zero.  */
#endif

	unsigned char       section_length_b:8;
	/* @todo consider merging these 2 into 1 using int or XULONG and everywhere else*/
	unsigned char 	ts_id_a:8; /* 16 bits user defined data. Value not important to demuxers or players.  */
	unsigned char 	ts_id_b:8;

#ifdef MS_LITTLE_ENDIAN
	unsigned char 	current_next_indicator:1; /* If 0, table data isn't applicable yet (becomes applicable when set to 1)  */
	unsigned char 	version_number:5; /* Table version number. Incremented by 1 when data in table changes. Wraps around from 31 to 0.  */
	unsigned char 	reserved2:2; /* Always set to binary '11' */
#else	
	unsigned char 	reserved2:2; /* Always set to binary '11' */
	unsigned char 	version_number:5; /* Table version number. Incremented by 1 when data in table changes. Wraps around from 31 to 0.  */
	unsigned char 	current_next_indicator:1; /* If 0, table data isn't applicable yet (becomes applicable when set to 1)  */
#endif
	
	unsigned char 	section_number:8; /* Index of this section in the sequence of all PAT table sections. First section is numbered 0  */
	
	unsigned char 	last_section_number:8; /* Index of last section of PAT table  */
	unsigned char 	program_number_a:8; 
	unsigned char 	program_number_b:8;

#ifdef MS_LITTLE_ENDIAN
	unsigned char 	pmt_pid_a:5; /* packets with this PID are assumed to be PMT tables */
	unsigned char 	reserved3_:3; /* Always set to binary '111' */
#else
	unsigned char 	reserved3_:3; /* Always set to binary '111' */
	unsigned char 	pmt_pid_a:5; /* packets with this PID are assumed to be PMT tables */
#endif
	unsigned char 	pmt_pid_b:8;  /* the rest 8 bits of the 13 bits pid length */
	unsigned char       crc[4];    /* 32 bits */
    };    					          

    
    /* Ensure that the TS_HEADER won't contain vtable:
     *  We want to be sure that the object contains data only
     */
    struct _PREVENT_VIRTUAL
    {
	union _prevent_virtual
	{ PAT_SECTION th; };
    };
 


    /*************** Data members ********************/
    STATIC_BUFFER<pat_max_size> m_raw_data; /* holds the raw data */
    
} ; /* end of MS_PAT_SECTION */






/** 
 * @brief Checks the TS payload data, if it is ECM packet
 * @param p_payload_data - data to check
 * 
 * @return - true if ECM recognized
 * 
 * @temporal synchronous, immediate
 * @sa 
 */
bool IsEcmTableId(const char *p_payload_data);

  


class MS_PMT_SECTION_FLYWEIGHT
{
public:

    /** 
     * @brief Ctor
     * 
     * @temporal synchronous, immediate
     */
    MS_PMT_SECTION_FLYWEIGHT();

    /** 
     * @brief point to new data
     * 
     * @param p_data - new data
     * @param size   - new data size
     * 
     * @return - false if no room, true otherwise
     * @temporal synchronous, immediate
     */
    bool Set(char *p_data, size_t size);


    /** 
     * @brief Resets the buffer
     * 
     * @temporal synchronous, immediate
     */
    void Reset();


    /** 
     * @brief Checks the actual data size
     * @return data size in the buffer
     * @temporal synchronous, immediate
     * @sa 
     */
    size_t Size() const;

    
    /** 
     * @brief Get pointer to the buffer
     * @return address of the first byte in buffer
     * 
     * @temporal synchronous, immediate 
     * @sa 
     */
    const char *Data() const;

    bool        IsValid() const;
    unsigned short GetPcrPid() const;


private:

    bool        Parse();

    struct PMT_SECTION_HEADER
    {
	unsigned short GetPcrPid() const;


    private:
	unsigned char       pointer_field:8; /* Present if payload_unit_start_indicator bit is set in the TS header bytes. Generally 0x00 for PMT */
        unsigned char       table_id:8; /* Table ID, always 0x02 for PMT */

#ifdef MS_LITTLE_ENDIAN
	unsigned char       section_length_a:4; /* Informs how many programs are listed below by specifying the number of bytes of this section, 
						starting immediately following this field and including the CRC. First two bits must be zero.  */
	unsigned char       reserved1:2; /* Always set to binary '11' */
	unsigned char       zero:1; /* Always 0 for PAT */
	unsigned char       section_syntax_indicator:1; 
#else
	unsigned char       section_syntax_indicator:1; 
	unsigned char       zero:1; /* Always 0 for PAT */
	unsigned char       reserved1:2; /* Always set to binary '11' */
	/* @todo consider merging these 2 into 1 using int or XULONG and everywhere else*/
	unsigned char       section_length_a:4; /* Informs how many programs are listed below by specifying the number of bytes of this section, 
						starting immediately following this field and including the CRC. First two bits must be zero.  */
#endif
	unsigned char       section_length_b:8;

	/* @todo consider merging these 2 into 1 using int or XULONG and everywhere else*/
	unsigned char 	program_number_a:8; /* 16 bits user defined data. Value not important to demuxers or players.  */
	unsigned char 	program_number_b:8;

#ifdef MS_LITTLE_ENDIAN
	unsigned char 	current_next_indicator:1; /* If 0, table data isn't applicable yet (becomes applicable when set to 1)  */
	unsigned char 	version_number:5; /* Table version number. Incremented by 1 when data in table changes. Wraps around from 31 to 0.  */
	unsigned char 	reserved2:2; /* Always set to binary '11' */
#else	
	unsigned char 	reserved2:2; /* Always set to binary '11' */
	unsigned char 	version_number:5; /* Table version number. Incremented by 1 when data in table changes. Wraps around from 31 to 0.  */
	unsigned char 	current_next_indicator:1; /* If 0, table data isn't applicable yet (becomes applicable when set to 1)  */
#endif
	unsigned char 	section_number:8;      /* Always 0 for PMT */
	unsigned char 	last_section_number:8; /* Always 0 for PMT */

#ifdef MS_LITTLE_ENDIAN
	unsigned char 	pcr_pid_a:5; /* packets with this PID are assumed to be PMT tables */
	unsigned char 	reserved3_:3; /* Always set to binary '111' */
#else
	unsigned char 	reserved3_:3; /* Always set to binary '111' */
	unsigned char 	pcr_pid_a:5; /* packets with this PID are assumed to be PMT tables */
#endif
	unsigned char 	pcr_pid_b:8;  /* the rest 8 bits of the 13 bits pid length */

#ifdef MS_LITTLE_ENDIAN
	unsigned char 	program_info_length_a:4; /* packets with this PID are assumed to be PMT tables */
	unsigned char 	reserved4_:4; /* Always set to binary '111' */
#else
	unsigned char 	reserved4_:4; /* Always set to binary '111' */
	unsigned char 	program_info_length_a:4; /* packets with this PID are assumed to be PMT tables */
#endif
	unsigned char   program_info_length_b:8; /*Sum size of following program descriptors. First two bits must be zero.*/
    };    					          


    /*  Add program descriptor fields, if needed */

    /* this prevents implicit addition of vptr to the structs: */
    struct _PREVENT_VIRTUAL
    {
	union _prevent_virtual
	{
	    PMT_SECTION_HEADER ph;
	};
    };


    char               *m_p_data;        /*  beginning of data */
    size_t              m_data_size;     /* current buffer size */
    PMT_SECTION_HEADER *m_p_pmt_header;  /* beginning of PMT header data */


}; /* class MS_PMT_SECTION */
  
}; /* MSCPP */


#endif /* __cplusplus */

#endif /* _MS_TS_HPP_ */
