 /*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Author : Nitzachon Azani
  \Created : 10/9/2005 11:14:36 AM
  \Implementation details: An implementation of a bi-sirectional static list.
                           the charecters of the list:
                           1) Implemeted as an array
                           2) Produce handles for any item.
                           3) Enable to override an entry if the list is full.
                           4) Keep the handles even after they were override!
                           Note: 
                                 a) When an element was override the system will keep 
                                    the handle of the old one for a limited period 
                                    which will be equal to ULONG_MAX/[number of items].
                                 b) An example for using this list you can find in the
                                    description of BIDRCTLST_Construct function (in the h file).
                                 c) Note that this list is limited to 64k entries!
                                    This could be changed easily by changing all the list references to unsigned long!
                                 d) void *data; in BIDRCTLST_ELEMENT can be taken off and be calculated each call!
                                    so I choose performance versus memory. (4 bytes for each element, 
                                    before calculating the alignment)

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>

/* project include files */
#include "xutils_common.h"
#include "bidirect_list.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("BIDRCTLST", XUTL)

#define BIDRCTLST_MAX_HANDLE_SIZE 0xFFFFFFFF
#define BIDRCTLST_ILLEGAL_ELEMENT_REFERENCE 0xFFFF

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC void BIDRCTLST_SetToStartPosition(_in_out_ BIDRCTLST * this,
										    _in_ E_BIDRCTLST_ORDER order);

/*---------------------------------------------------------------------------*/
PRVFUNC void BIDRCTLST_MoveToNextPosition(_in_out_ BIDRCTLST * this,
										    _in_ E_BIDRCTLST_ORDER order);
/*!<
  \Description: The function assumed that the last_search_position != BIDRCTLST_ILLEGAL_ELEMENT_REFERENCE
  \Parameters: 
      \- this : 
      \- order : 
  \Returns: 
\*---------------------------------------------------------------------------*/

PRVFUNC void BIDRCTLST_MakeNewEntry(_in_out_ BIDRCTLST * this,
                                    _in_ XUSHORT Index);

PRVFUNC void BIDRCTLST_SetNewHandle(_in_out_ BIDRCTLST * this,
                                    _in_ XUSHORT Index);

PRVFUNC void BIDRCTLST_EmptyEntry(_in_out_ BIDRCTLST * this,
                                  _in_ XUSHORT Index);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC void BIDRCTLST_Construct(_in_out_ BIDRCTLST * this,
                         _in_ BIDRCTLST_ELEMENT list[],
                         _in_ XUSHORT num_elements,
                         _in_ void *buff, 
                         _in_ XUSHORT data_size)
{
    XDEBUG_DEFINE_FUNC(BIDRCTLST_Construct)

    int i;

    /*data_size have to be multiple of num_elements*/
    XDEBUG_ASSERT( (data_size%num_elements)==0 );

    /*Initialize the BIDRCTLST object*/
    this->buff_begin=buff; 
    this->list=list;
    this->element_size=data_size/num_elements;
    this->num_elements=num_elements;
    this->oldest_element=BIDRCTLST_ILLEGAL_ELEMENT_REFERENCE;
    this->newest_element=BIDRCTLST_ILLEGAL_ELEMENT_REFERENCE;
    this->elements_available=0;
	this->last_search_position=BIDRCTLST_ILLEGAL_ELEMENT_REFERENCE;
	this->last_search_order=BIDRCTLST_OLD;

    /*Initialize the list*/
    for(i=0;i<num_elements;i++)
    {
        list[i].handle=i;
        list[i].newer_element=BIDRCTLST_ILLEGAL_ELEMENT_REFERENCE;
        list[i].older_element=BIDRCTLST_ILLEGAL_ELEMENT_REFERENCE;
        list[i].data=XNULL;
    }
}

/*===========================================================================*/
PUBFUNC XSTATUS BIDRCTLST_Add(_in_out_ BIDRCTLST * this,
                     _in_ void *data_element,
                     _in_ XUSHORT size_of_element,
                     _in_ XBOOL override_last,
                     _out_ XULONG *handle)
{
    XDEBUG_DEFINE_FUNC(BIDRCTLST_Add)

    XUSHORT current_element;

    /*If the size is bigger then the client allocated size -> return*/
    if( size_of_element > this->element_size )
    {
        XDEBUG_ASSERT_ZERO("THE SIZE IS BIGGER THEN THE CLIENT ALLOCATED SIZE!");
        return XSTATUS_ERROR;
    }

    /*If the list is not full we need to find an empty entry*/
    if(this->num_elements > this->elements_available)
    {
		current_element=0;
		while(this->list[current_element].data != XNULL )
		{
			XDEBUG_ASSERT( current_element < this->elements_available );/*An empty item should have been found already!*/
			current_element++;
		}
        /*Prepare the new entry*/
        BIDRCTLST_MakeNewEntry(this,current_element);
        
    }
    /*Else we need to override the old one*/
    else
    {
        if(override_last==XFALSE)
            return XSTATUS_ERROR;
        current_element=this->oldest_element;/*The reason we use local variable because this->oldest_element can be change*/
        BIDRCTLST_EmptyEntry(this,current_element);
        BIDRCTLST_SetNewHandle(this,current_element);
        BIDRCTLST_MakeNewEntry(this,current_element);
    }

    /*Set the data in the list*/
    memcpy(this->list[current_element].data,data_element,size_of_element);

    *handle=this->list[current_element].handle;

    return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS BIDRCTLST_Get(_in_out_ BIDRCTLST * this,
                                         _in_ XULONG handle,
                                         _in_ XUSHORT size_of_element,
                                         _out_ void *data_element)
{
    XDEBUG_DEFINE_FUNC(BIDRCTLST_Get)

    XUSHORT Index;

    /*If the size is bigger then the client allocated size -> return*/
    if( size_of_element > this->element_size )
    {
        XDEBUG_ASSERT_ZERO("THE SIZE IS BIGGER THEN THE CLIENT ALLOCATED SIZE!");
        return XSTATUS_ERROR;
    }

    /*Find the index from the handle*/
    Index=(XUSHORT)(handle % this->num_elements);

    /*If the element have been override*/
    if( handle != this->list[Index].handle)
        return XSTATUS_NOT_AVAILABLE;

    /*If the element was released already*/
    if( this->list[Index].data == XNULL )
        return XSTATUS_ERROR;

    /*Copy the data*/
    memcpy(data_element,this->list[Index].data,size_of_element);

    return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS BIDRCTLST_Set(_in_out_ BIDRCTLST * this,
                                         _in_ XULONG handle,
                                         _in_ XUSHORT size_of_element,
                                         _in_ void *data_element)
{
    XDEBUG_DEFINE_FUNC(BIDRCTLST_Set)

    XUSHORT Index;

    /*If the size is bigger then the client allocated size -> return*/
    if( size_of_element > this->element_size )
    {
        XDEBUG_ASSERT_ZERO("THE SIZE IS BIGGER THEN THE CLIENT ALLOCATED SIZE!");
        return XSTATUS_ERROR;
    }

    /*Find the index from the handle*/
    Index=(XUSHORT)(handle % this->num_elements);

    /*If the element have been override*/
    if( handle != this->list[Index].handle)
        return XSTATUS_NOT_AVAILABLE;

    /*If the element was released already*/
    if( this->list[Index].data == XNULL )
        return XSTATUS_ERROR;

    /*Copy the data*/
    memcpy(this->list[Index].data,data_element,size_of_element);

    return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS BIDRCTLST_Release(_in_out_ BIDRCTLST * this,
                                  _in_ XULONG handle)
{
    XDEBUG_DEFINE_FUNC(BIDRCTLST_Release)

    XUSHORT Index;

    /*Find the index from the handle*/
    Index=(XUSHORT)(handle % this->num_elements);

    /*If the element have been override*/
    if( handle != this->list[Index].handle)
        return XSTATUS_NOT_AVAILABLE;

    /*If the element was released already*/
    if( this->list[Index].data == XNULL )
        return XSTATUS_ERROR;

    /*Empty the entry*/
    BIDRCTLST_EmptyEntry(this,Index);

    return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC void* BIDRCTLST_Find(_in_out_ BIDRCTLST * this,
                             _in_ E_BIDRCTLST_ORDER order,
						     _in_ const void *keyval,
							 _in_ unsigned char (*cmp)(_in_ const void * const keyval,_in_ const void * const datum),
							 _out_ XULONG *handle)
{
    XDEBUG_DEFINE_FUNC(BIDRCTLST_Find)

    XUSHORT found_position=BIDRCTLST_ILLEGAL_ELEMENT_REFERENCE;

	/*Set the pointer to the first item*/
	BIDRCTLST_SetToStartPosition(this,order);

	while(this->last_search_position != BIDRCTLST_ILLEGAL_ELEMENT_REFERENCE)
	{
		if( cmp(keyval,this->list[this->last_search_position].data) )
		{
            found_position=this->last_search_position;
            BIDRCTLST_MoveToNextPosition(this,order); /*we need to move the pointer to the next position*/
			*handle=this->list[found_position].handle;
			return (this->list[found_position].data);
		}

		/*move the index to the next item*/
		BIDRCTLST_MoveToNextPosition(this,order);
	}

	return XNULL;
}

/*===========================================================================*/
PRVFUNC void BIDRCTLST_SetToStartPosition(_in_out_ BIDRCTLST * this,
										    _in_ E_BIDRCTLST_ORDER order)
{
    XDEBUG_DEFINE_FUNC(BIDRCTLST_SetToStartPosition)

    switch(order)
    {
        case BIDRCTLST_OLD:
            this->last_search_position=this->oldest_element;
            this->last_search_order=order;
            break;

        case BIDRCTLST_NEW:
            this->last_search_position=this->newest_element;
            this->last_search_order=order;
            break;

        case BIDRCTLST_CONTINUE:
            /*Nothing to do here*/
            break;

        default:
            XDEBUG_ASSERT_ZERO("THERE IS A WRONG SEARCH ORDER!");
    }
}

/*===========================================================================*/
PRVFUNC void BIDRCTLST_MoveToNextPosition(_in_out_ BIDRCTLST * this,
										    _in_ E_BIDRCTLST_ORDER order)
{
    XDEBUG_DEFINE_FUNC(BIDRCTLST_MoveToNextPosition)
    
    E_BIDRCTLST_ORDER current_order=order;

    XDEBUG_ASSERT(this->last_search_position != BIDRCTLST_ILLEGAL_ELEMENT_REFERENCE );

    if( current_order == BIDRCTLST_CONTINUE )
        current_order=this->last_search_order;

    switch(current_order)
    {
        case BIDRCTLST_OLD:
            this->last_search_position=this->list[this->last_search_position].newer_element;
            break;

        case BIDRCTLST_NEW:
            this->last_search_position=this->list[this->last_search_position].older_element;
            break;

        default:
            XDEBUG_ASSERT_ZERO("THERE IS A WRONG SEARCH ORDER!");
    }
}

/*===========================================================================*/
PRVFUNC void BIDRCTLST_MakeNewEntry(_in_out_ BIDRCTLST * this,
                                    _in_ XUSHORT Index)
{
    XDEBUG_DEFINE_FUNC(BIDRCTLST_MakeNewEntry)

    /*Update the previous element*/
	/*mika added only update if not the first event*/
	/*MF@NDS:01/02/2007 don't set next of last element for the first element,as last doesn't exist*/

	if(this->elements_available != 0){
		this->list[this->newest_element].newer_element=Index;
	}
    /*Update the element*/
    this->list[Index].older_element=this->newest_element;
    this->list[Index].data=this->buff_begin + (Index*this->element_size);/*allocate the memory*/

    /*Update the object*/
    if(this->elements_available == 0)
        this->oldest_element=Index;
    this->newest_element=Index;
    this->elements_available++;

}


/*===========================================================================*/
PRVFUNC void BIDRCTLST_EmptyEntry(_in_out_ BIDRCTLST * this,
                                  _in_ XUSHORT Index)
{
    XDEBUG_DEFINE_FUNC(BIDRCTLST_EmptyEntry)

    /*If it is already empty return*/
    if(this->list[Index].data == XNULL)
        return;

    /*Update the search pointer if it is been deleted*/
    if( (this->last_search_position != BIDRCTLST_ILLEGAL_ELEMENT_REFERENCE )&&
        ( Index == this->last_search_position ) )
        BIDRCTLST_MoveToNextPosition(this,BIDRCTLST_CONTINUE);

    /*handle the older entry*/
    if(this->list[Index].older_element != BIDRCTLST_ILLEGAL_ELEMENT_REFERENCE)
    {
        this->list[this->list[Index].older_element].newer_element=this->list[Index].newer_element;
    }
    else
    {
        /*Update the oldest pointer*/
         this->oldest_element=this->list[Index].newer_element;
    }

    /*handle the newer entry*/
    if(this->list[Index].newer_element != BIDRCTLST_ILLEGAL_ELEMENT_REFERENCE)
    {
        this->list[this->list[Index].newer_element].older_element=this->list[Index].older_element;
    }
    else
    {
        /*Update the newest pointer*/
        this->newest_element=this->list[Index].older_element;
    }

    /*handle the entry itself*/
    this->list[Index].older_element=BIDRCTLST_ILLEGAL_ELEMENT_REFERENCE;
    this->list[Index].newer_element=BIDRCTLST_ILLEGAL_ELEMENT_REFERENCE;
    this->list[Index].data=XNULL;
    this->elements_available--;

}

/*===========================================================================*/
PRVFUNC void BIDRCTLST_SetNewHandle(_in_out_ BIDRCTLST * this,
                                    _in_ XUSHORT Index)
{
    XDEBUG_DEFINE_FUNC(BIDRCTLST_SetNewHandle)

    /*If the handle is get to the maximum start from begining*/
    if( (BIDRCTLST_MAX_HANDLE_SIZE - this->list[Index].handle) < this->num_elements )
        this->list[Index].handle=Index;
    else
        this->list[Index].handle=this->list[Index].handle+this->num_elements;
}



