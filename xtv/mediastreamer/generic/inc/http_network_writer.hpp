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

/** @addtogroup http_network_writer http_network_writer
 * @{
 */
/**
 *
 * @file   http_network_writer.h
 * @author Amiel Fisher
 * @date   Mon May 31 10:51:57 2010
 *
 * @brief
 *
 *
 * <b>Module's FSM:</b>
 *
 *  \htmlonly <a href="../../low_level_design/http_network_writer.mdl"> Link to FSM diagram </a> \endhtmlonly
 */


#ifndef _HTTP_NETWORK_WRITER_HPP_
#define _HTTP_NETWORK_WRITER_HPP_

/*****************************************************************************\
 \Include files
 \*****************************************************************************/
/* system include files */

/* project include files */
#include "network_writer.hpp"


/*****************************************************************************\
\Definitions
\*****************************************************************************/

#ifdef __cplusplus
namespace MSCPP {

/* HTTP Network Writer object */
class HTTP_NETWORK_WRITER : public NETWORK_WRITER , private virtual NonCopyable
{

public:			  
    /* ctor */
    HTTP_NETWORK_WRITER(_in_ int    		 socket_fd,
			_in_ NET_WRITE_NFY_FUNC  p_clbk_func,
			_in_ void               *p_user_data);
    /* detor */
    ~HTTP_NETWORK_WRITER(); 
    /* HTTP protocol has no limit on quantum size, so return "1" */
    virtual int  GetQuantumSize() { return 1; };

protected:

    virtual void  HandleOpenRequest();

    /* handles the write request */
    virtual void HandleWriteRequest(NET_WRITE_CONTENT 	*p_net_content_array,
				    unsigned int 	 net_content_array_size);
    virtual void  HandleCloseRequest(void);
private:  
    /*-------------------*/
    /* Private functions */
    /*-------------------*/

    /*-------------------*/
    /* Private members */
    /*-------------------*/
    int    m_socket_fd;

};
}; /*namespace MSCPP*/
#endif /* __cplusplus */

/** @} end addtogroup http_network_writer
 */
#endif /* _HTTP_NETWORK_WRITER_HPP_*/
