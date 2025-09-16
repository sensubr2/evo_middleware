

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

/** @addtogroup ms_templates ms_templates
 * @{
 */
/**
 * 
 * @file   ms_templates.hpp
 * @author Uri Faynberg
 * @date   Sun Jun 16 21:29:36 2013
 * 
 * @brief  template classes for Media Streamer
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/ms_templates.mdl"> Link to FSM diagram </a> \endhtmlonly
 */

#ifndef _MS_TEMPLATES_HPP_
#define _MS_TEMPLATES_HPP_


/***************************************************************************** \
 \Include files								    
 \*****************************************************************************/
#ifdef __cplusplus
extern "C" 
{
#endif

/* system include files */							    
#include <string.h> /* for memcpy */

#ifdef __cplusplus
}
#endif

/* project include files */						    


/***************************************************************************** \
\Definitions								    
\*****************************************************************************/


/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/


/*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/


/** @} end addtogroup ms_templates
 */

#ifdef __cplusplus

namespace MSCPP
{

/** 
 * @brief Template class to hold and treat a fixed-size buffer
 * - t_buf_capacity - size of a buffer in bytes 
 */
template<size_t t_buf_capacity>
class STATIC_BUFFER
{
public:

    /** 
     * @brief default Ctor - just resets the size
     * @temporal synchronous, immediate 
     */
    STATIC_BUFFER() :m_size(0) {}

    /** 
     * @brief Ctor - stores up to t_buf_capacity bytes to the buffer
     * @param p_data - input buffer
     * @param size   - size of input buffer
     * 
     * @temporal synchronous, immediate 
     */
    STATIC_BUFFER(const char *p_data, size_t size)
	:m_size(0)
    {
	/* cut the data if needed */
	size = min(size, Capacity());
	Append(p_data, size);
    }

    /** 
     * @brief copy ctor - gets STATIC_BUFFER of any size
     * @param other - object to copy
     * 
     * @temporal synchronous, immediate
     */
    template<size_t t_other_size>
    STATIC_BUFFER(const STATIC_BUFFER<t_other_size> &other)
	:m_size(0)
    {
	/* cut the length if needed */
	size_t size = min(other.Size(), Capacity());
	Append(other.Data(), size);
    }

    /** 
     * @brief replace the buffer content with new data
     * 
     * @param p_data - new data
     * @param size   - new data size
     * 
     * @return - false if no room, true otherwise
     * @temporal synchronous, immediate
     */
    bool Set(const char *p_data, size_t size)
    {
	Reset();
	return Append(p_data, size);
    }


    /** 
     * @brief Resets the buffer
     * 
     * @temporal synchronous, immediate
     */
    void        Reset() { m_size = 0; }


    /** 
     * @brief Checks the actual data size
     * @return data size in the buffer
     * @temporal synchronous, immediate
     * @sa 
     */
    size_t      Size() const { return m_size; }


    /** 
     * @brief Max bytes the object can contain
     * @return max bytes
     * 
     * @temporal synchronous, immediate
     */
    size_t      Capacity() const { return t_buf_capacity; }


    /** 
     * @brief check if the buffer contains no data
     * @return true if empty
     * 
     * @temporal synchronous, immediate
     * @sa 
     */
    bool        Empty() const { return (Size() == 0); }

    
    /** 
     * @brief Get pointer to the buffer
     * @return address of the first byte in buffer
     * 
     * @temporal synchronous, immediate 
     * @sa 
     */
    const char *Data() const { return m_data; }

    /** 
     * @brief const references the byte in given position
     * @param pos - requested position
     * @return reference to the requested byte
     * 
     * @temporal synchronous, immediate 
     */
    const char &operator[](size_t pos) const { return m_data[pos]; }


    /** 
     * @brief const references the byte in given position
     * @param pos - requested position
     * @return reference to the requested byte, may be assigned
     * 
     * @temporal synchronous, immediate 
     */
    char       &operator[](size_t pos) { return m_data[pos]; }

    /** 
     * @brief Append given data to the end of existing data in the buffer
     * @param p_data - new data
     * @param size   - new data size
     * 
     * @return true if there's enough room to append, false otherwise
     *          Note - if no enough room - data discarded
     * @temporal synchronous/asynchronous, immediate/long 
     */
    bool Append(const char *p_data, size_t size)
    {
	bool has_room = ((Capacity() - Size()) >= size);
	if (has_room)
	{
	    memcpy(&m_data[m_size], p_data, size);
	    m_size += size;
	}

	return has_room;
    }

    /** 
     * @brief Appends the content of a STATIC_BUFFER of any size
     *         to the end of existing data
     * @param other - another buffer
     * 
     * @return true if there's enough room to append, false otherwise
     *         Note - if no enough room - data discarded
     * 
     * @temporal synchronous, immediate
     * @sa 
     */
    template<size_t t_other_size>
    bool Append(const STATIC_BUFFER<t_other_size> &other)
    {
	return Append(other.Data(), other.Size());
    }

private:
    char m_data[t_buf_capacity]; /* data buffer */
    size_t m_size;               /* current actual data amount */
};



};

#endif /* __cplusplus */

#endif /* _MS_TEMPLATES_HPP_ */
