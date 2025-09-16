/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

general network container.
The T class must implememnt :
1. ToString() for Print()
2. IsEqual(T) for Find()
3. operator= for Insert()
4. PrintHeader() for print()


    
\*****************************************************************************/

#ifndef _NET_CONTAINER_HPP_
#define _NET_CONTAINER_HPP_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#ifdef __cplusplus
extern "C" 
{
#endif
    /* includes of c header files */ 
#include "ms.h" 	/* for MS_STATUS */
#include "ms_utils.hpp"

#ifdef __cplusplus
}
#endif
/* includes of cpp header files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Class
\*****************************************************************************/
#ifdef __cplusplus
namespace MSCPP
{

    template <class T>       
    class NET_CONTAINER
    {
    public:
	
	/*************        DEFINTIONS         *************/
#define MAX_CONTAINER_SIZE 10
	/************      VIRTUAL METHODS       *************/
	
	/*************         METHODS           *************/
	
	/** 
	 * @brief class constructor
	 *
	 */
	NET_CONTAINER() : m_size(0), m_iteration_index(0)
	    {}
	
	/** 
	 * @brief class destructor
	 * 
	 */
	virtual ~NET_CONTAINER() 
	    {}	
	
	/** 
	 * @brief returns the current number of elements in this instance
	 * 
	 * @return 
	 * 
	 * @temporal synchronous, immediate 
	 */
	unsigned int  Size() const
	    {
		return m_size;
	    }

	/** 
	 * @brief return the max container size
	 * 
	 * @return 
	 * 
	 * @temporal synchronous, immediate
	 */
	unsigned int MaxSize() const
	    {
		return MAX_CONTAINER_SIZE;
	    }
	
	
	/** 
	 * @brief Add the given element in the next place in container array.
	 * 
	 * @param p_element the element to insert 
	 * 
	 * @return if there is no place, return MS_STATUS_ERROR
	 * 
	 * @temporal synchronous, immediate
	 */
	MS_STATUS Insert(_in_ T const *p_element)
	    {
		MS_STATUS ms_status = MS_STATUS_OK;
		if (m_size == MAX_CONTAINER_SIZE)
		{
		    ms_status = MS_STATUS_ERROR;
		}
		else
		{
		    m_array[m_size] = *p_element;
		    m_size++;
		}
		return ms_status;
	    }
	
	/** 
	 * @brief clear all object data
	 * 
	 * @return 
	 * 
	 * @temporal synchronous, immediate 
	 */
	void Clear()
	    {
		m_size = 0;
		m_iteration_index = 0;
	    }
	
	/** 
	 * @brief begin iterator 
	 * 
	 * @return 
	 * 
	 * @temporal synchronous, immediate
	 */
	void Begin()
	    {
		m_iteration_index = 0;
	    }
	
	/** 
	 * @brief return the next available element in the container
	 * 
	 * AKATZ - do we want a safetify check to get the current_index from the user
	 * @return NULL incase of inavlid
	 * 
	 * @temporal synchronous, immediate
	 */
	T *GetNext(/* int current_index */)
	    {
		T *p_element;
		
		if (m_iteration_index >= m_size)
		{
		    p_element = (T*)XNULL;
		}
		else
		{
		    p_element = &m_array[m_iteration_index];
		    m_iteration_index++;
		}
		
		return p_element;
	    }
	
	/** 
	 * @brief print the container data
	 * 
	 * @return 
	 * 
	 * @temporal synchronous, immediate 
	 */
	void Print()
	    {
		/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
		//XDEBUG_DEFINE_FUNC_INFO("Print");			
			unsigned int i;
			for (i=0; i< m_size; i++)
			{			   
			    m_array[i].PrintHeader();
			    //XDEBUG_TRACE1_2("[%d].type = %s", i, header_info);
			}
#endif
	    }
	
	/** 
	 * @brief return an element from the container that match the given elemnt
	 * 
	 * @param p_other elemnt to compare to
	 * 
	 * @return a pointer to the first elemnt that match this type. 
	 * in case it doesn't exits return null.
	 * 
	 * @temporal synchronous, immediate 
	 */
	T *Find(_in_ T const *p_other)
	    {
		//XDEBUG_DEFINE_FUNC_INFO("Find");
		unsigned int i;
		for (i=0; i< m_size; i++)
		{
		    if (m_array[i].IsEqual(p_other) == XTRUE)
		    {
			//XDEBUG_TRACE1_1("found a match at i = %d", i);
			return &m_array[i];
		    }
		}
		
		return NULL;
	    }



	/** 
	 * @brief operator= implementation which perform shallow copy
	 * 
	 * @param p_other elemnt to copy
	 * 
	 * @temporal synchronous, immediate 
	 */
	void operator=(const T &p_other)
	    {
		Clear();
		p_other->Begin();
		for (XULONG i=0; i < p_other->Size(); i++)
		{
		    Insert(p_other->GetNext());
		}
		return;
	    }

	/************          MEMBERS           *************/

	
    protected:
	
	/*************        DEFINTIONS         *************/
	
	/************      VIRTUAL METHODS       *************/
	
	/*************         METHODS           *************/
	
	/************          MEMBERS           *************/
	T 		m_array[MAX_CONTAINER_SIZE];
	unsigned int 	m_size; /* number of elemnts in the array*/
	unsigned int 	m_iteration_index;	/* index for Iterator */
	
    private:
	/*************        DEFINTIONS         *************/
	
	/************      VIRTUAL METHODS       *************/
	
	/*************         METHODS           *************/
	
	/************          MEMBERS           *************/
	
    };
};	
#endif   /* _cplusplus_ */
#endif /* _NET_CONTAINER_HPP_ */
