/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Author : Nitzachon Azani
  \Created : 10/9/2005 11:14:36 AM
  \Purpose: The header file for bi-sirectional static list.
            for more details see in the file header of "bidirect_list.c"
            Note that this list is limited to 64k entries!
            This could be changed easily by changing all the list references to unsigned long!

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
#ifndef _BIDIRECT_LIST_H_
#define _BIDIRECT_LIST_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"
#include "xdebug.h"

/* project include files */



/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*The order you want to search in the list*/
typedef enum _E_BIDRCTLST_ORDER
{
    BIDRCTLST_OLD, /*from oldest to the newest*/
    BIDRCTLST_NEW,  /*from newest to oldest*/
	BIDRCTLST_CONTINUE  /*continue the search from the last searched position*/
}E_BIDRCTLST_ORDER;

typedef struct _BIDRCTLST_ELEMENT
{
    XULONG handle;
    XUSHORT older_element;
    XUSHORT newer_element;
    void *data; /*it can be take off and be calculated each call!*/
}BIDRCTLST_ELEMENT;

typedef struct _BIDRCTLST
{
    BIDRCTLST_ELEMENT *list;
    XUCHAR *buff_begin;
    XUSHORT element_size;  /*the memory size of the list*/ 
	XUSHORT num_elements;  /*the number of elements in the list*/
    XUSHORT oldest_element; /*pointer to the oldest element the have been used*/
    XUSHORT newest_element; /*pointer to the newest element*/
    XUSHORT elements_available; /*number of elements that is been used*/
	XUSHORT last_search_position; /*the last search position - used for continuion search*/
	E_BIDRCTLST_ORDER last_search_order; /*the last order search*/
}BIDRCTLST;



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC void BIDRCTLST_Construct(_in_out_ BIDRCTLST * this,
                         _in_ BIDRCTLST_ELEMENT list[],
                         _in_ XUSHORT num_elements,
                         _in_ void *buff, 
                         _in_ XUSHORT data_size);
/*!<
  \Description: Initialized the BIDRCTLST object
  \Parameters: 
      \- this : The BIDRCTLST object
      \- list[] : pointer to the list allocated by the client
      \- num_elements : the number of element
      \- buff : pointer to the begining of the memory block allocked by the client for saving the client data.
      \- data_size : the size of buffer

        Note that the element size is calculated as data_size/num_elements!
  \Returns: 

  \Example:
        BIDRCTLST bidrctlst;
        BIDRCTLST_ELEMENT element[MAX_LIST_ITEMS];
        ClientData client_data[MAX_LIST_ITEMS];//the data we want to handle in the list
        BIDRCTLST_Construct(&bidrctlst,element,MAX_LIST_ITEMS,client_data,sizeof(client_data));

\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS BIDRCTLST_Add(_in_out_ BIDRCTLST * this,
                     _in_ void *data_element,
                     _in_ XUSHORT size_of_element,
                     _in_ XBOOL override_last,
                     _out_ XULONG *handle);
/*!<
  \Description: add an item to the list
  \Parameters: 
      \- this : The BIDRCTLST object
      \- data_element : pointer to the data of the element
      \- size_of_element : the size of the element data
                           Note that it have to be equel or less then then the element size (=data_size/num_elements)
      \- override_last : XTRUE or XFALSE determine whether to override other element or not - 
                         applicable only if the list is full.
      \- handle : handle to the element
  \Returns: 
            XSTATUS_OK in success
            XSTATUS_ERROR if the list is full and override_last=XFALSE
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS BIDRCTLST_Get(_in_out_ BIDRCTLST * this,
                                         _in_ XULONG handle,
                                         _in_ XUSHORT size_of_element,
                                         _out_ void *data_element);
/*!<
  \Description: Get the data of a specific element according to the handle.
                The function copy data to "data_element"
  \Parameters: 
      \- this : The BIDRCTLST object
      \- handle : handle to the element data
      \- size_of_element : the size of the element
      \- data_element : pointer to a memory to be copied for the element data
  \Returns: 
            XSTATUS_OK in success
            XSTATUS_ERROR if the handle was released already
            XSTATUS_NOT_AVAILABLE if the handle is not available anymore (was override)
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS BIDRCTLST_Set(_in_out_ BIDRCTLST * this,
                                         _in_ XULONG handle,
                                         _in_ XUSHORT size_of_element,
                                         _in_ void *data_element);
/*!<
  \Description: Set the data of a specific element according to the handle.
  \Parameters: 
      \- this : The BIDRCTLST object
      \- handle : handle to the element data
      \- size_of_element : the size of the element
      \- data_element : pointer to a memory to be copied for the element data
  \Returns: 
            XSTATUS_OK in success
            XSTATUS_ERROR if the handle was released already
            XSTATUS_NOT_AVAILABLE if the handle is not available anymore (was override)
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS BIDRCTLST_Release(_in_out_ BIDRCTLST * this,
                                  _in_ XULONG handle);
/*!<
  \Description: Release the entry in the stream according to the handle.
                from now the handle value could be use again.
  \Parameters: 
      \- this : The BIDRCTLST object
      \- handle : handle to the element data
  \Returns: 
            XSTATUS_OK in success
            XSTATUS_ERROR if the handle was released already
            XSTATUS_NOT_AVAILABLE if the handle is not available anymore (was override)
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void* BIDRCTLST_Find(_in_out_ BIDRCTLST * this,
                             _in_ E_BIDRCTLST_ORDER order,
						     _in_ const void *keyval,
							 _in_ unsigned char (*cmp)(_in_ const void * const keyval, _in_ const void * const datum),
							 _out_ XULONG *handle);
/*!<
  \Description: find the current item according to the compare function.
                Note that
  \Parameters: 
      \- this : The BIDRCTLST object
      \- order : the order for the search please see E_BIDRCTLST_ORDER decleration!
      \- keyval : the value to search for
      \- cmp :  the compare function which implemented by the client
                The keyval= a pointer for a value to compare with.
                The datum = pointer to the element
                The function will return XTRUE if equal or XFALSE if not equal.
      \- handle : handle to the data - valid only if we found any item!
  \Returns: 
		void* = pointer to the data if found, else XNULL
\*===========================================================================*/


#endif /* _BIDIRECT_LIST_H_ */
