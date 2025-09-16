#ifndef LOCAL_NET_LAYER_HPP
#define LOCAL_NET_LAYER_HPP
/*****************************************************************************\
 \Include files
 \*****************************************************************************/

/* system include files */

/* project include files */
#include "net_layer.hpp"
#include "ms_system_defs.h" /* for MS_MAX_HTTP_URL_LEN*/


/*****************************************************************************\
\Definitions
\*****************************************************************************/

#define SAM_CLIENT_ID (1)
#define HTTP_OK 200
#define HTTP_ERROR 404
#define BYTE_OFFSET_ONE (1)
/* range will be a string, which conatins start and end value 
  * Both start and end value is ULONG with 32 bits.
  * for e.g. xxxxxxxx - yyyyyyyy So length is 17 bytes including '\0' at the end.
  */
#define MAX_RANGE_STR_LENGTH (18)
/* MAX_USER_SPACE_BUF_SIZE should be LCM of sector size and 188,
  * which also should be greater than 65424 (which is ABR buffer size to read the data)
  */
#define MAX_USER_SPACE_BUF_SIZE (192512)
#define MAX_LEN_OF_DOT_3_EXTN_FILE (25)

#ifdef __cplusplus
namespace MSCPP
{
/* Local Network Reader object */
    class LOCAL_NET_LAYER : public NET_LAYER
    {
    public:
    /* ctor */

    LOCAL_NET_LAYER(_in_ NET_NFY_FUNC      p_clbk_func,
                             _in_ void              *p_user_data,
                             _in_ TRACE_ASSOCIATION *p_parent);
    /* detor */
    virtual ~LOCAL_NET_LAYER(); 

    /* public class funcitons */
    static MS_STATUS Init(void);
    static void Term(void);

    protected:
       
    /************      VIRTUAL METHODS       *************/
    virtual int GetQuantumSize();

    /* DoOperation in synchronous mode */

    virtual MS_STATUS DoOpen();
    virtual MS_STATUS DoRecv(_out_ NET_CONTAINER<NETWORK_HEADER> *p_headers);
    virtual MS_STATUS DoCancel();

    /*
         * @brief This function calls to the derived class SetOpt function on the caller thread.
         * 
         * @param p_set_opt_list pointer to a list of Setopt entries (each member includes type and value to set) 
         * @param list_num_entries num of entries in the list a bove
         * @temporal synchronous, called on the caller thread
         * @sa 
         */
	virtual MS_STATUS DoSetOpt(_in_ NET_SET_OPT_ENTRY *p_set_opt_list,
                                  _in_ int list_num_entries);
    
    /** 
        * @brief write http request into the socket, with additonal given headers in p_headers
        * 
        * @param p_headers struct contains the header to write.
        * @param num_headers num of valid header in the given struct to write.
        * 
        * @return 
        * 
        * @temporal synchronous, long 
        */
    virtual MS_STATUS DoSend(_in_ NET_CONTAINER<NETWORK_HEADER> *p_headers);

    /** 
        * @brief performing the actual http read operation action on a slave thared.
        * 
        * @param p_net_chunk_array pointer a list of chaunks data structs (pointer and length) to read from network
        * @param chunk_array_size the size of the list above
        * @param p_actual_bytes will contain the actually number of bytes read.
        * @param p_is_eof will contain XTRUE if server reached EOF.
        * 
        * @return 
        * 
        * @temporal synchronous, long 
        */

    virtual MS_STATUS DoRecv(_in_ NET_CONTAINER<NETWORK_CHUNK> *p_net_chunks,
                                _out_ unsigned int *p_actual_bytes,
                                _out_ XBOOL        *p_is_eof); 

    virtual MS_STATUS DoSend(_in_ NET_CONTAINER<NETWORK_CHUNK> *p_net_chunks,
                                _out_ unsigned int	*p_actual_bytes);

    /** 
     * @brief  currenly not implemented in this object
     * @pre 
     * 
     * @param p_headers 
     * @param p_actual_bytes 
     * 
     * @return 
     * 
     * @temporal synchronous/asynchronous, immediate/long 
     * @sa 
     */
    virtual MS_STATUS DoSendHeadersAndChunks(_in_ NET_CONTAINER<NETWORK_HEADER> 	*p_headers,
                                                        _in_ NET_CONTAINER<NETWORK_CHUNK> 	*p_net_chunks,
                                                        _out_ unsigned int 			*p_actual_bytes);
    virtual MS_STATUS DoClose(void);

    virtual MS_STATUS DoSuspend(void);

    private:

    /*-------------------*/
    /* Private methods */
    /*-------------------*/
    MS_STATUS SAMStatusToMsStatus(SAM_STATUS flm_status);
    char* GetPhysicalFileNameFromURL(char *p_url);
    void ReadRequestParamRange(char *text);
    void GetDotThreeExtnFileName(char *dot_3_ext_file, XULONG *flag);
    void testXtvfs(void);
    uint8_t* GetSectorAlignedAddress(uint8_t *p_buffer_ptr);
    uint32_t CalculateBytesToRead(uint32_t size);
    XULONG GetSectorSize(void);

    /*-------------------*/
    /* Private members */
    /*-------------------*/
    char               *p_physical_filename;
    XLONG              m_file_handle;
    XI64               m_file_size;
    XI64               m_start_val;
    XI64               m_end_val;
    XI64               m_total_bytes_read;
    XULONG             m_range_length;
    SAMXTVFSFileStatus m_file_stat;
    uint8_t            *m_p_aligned_buff;
    uint8_t            *m_p_allocated_buff;
    };
    
}; /* namespace MSCPP */

#endif /* __cplusplus */
/** @} end addtogroup flm_net_layer
 */

#endif /* LOCAL_NET_LAYER_HPP */

