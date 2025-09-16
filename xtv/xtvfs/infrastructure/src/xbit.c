/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV 
	Module:			XTVFS
	File:			xbit.c
	Author:			Ohad
	Date:			22/11/2006

	Description:	Manage bit masks
	History:

****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <string.h>
#include <assert.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/

/* project include files */
#include "xtvdisk.h"
#include "xbit.h"


#include "xtvfs_xdebug.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("xbit.c",XFS)

#define MAX_BITMAPS 2
#define CLUSTER_MINUS_1 512*64-1
#define XBIT_HANDLE_TO_PPARTNO(handle) handle / MAX_BITMAPS
#define XBIT_INTERNAL_HANDLE(handle)   handle % MAX_BITMAPS
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
unsigned char *bitmaps[MAX_NUM_PHYS_PARTS][MAX_BITMAPS];
int bitmaps_size[MAX_NUM_PHYS_PARTS][MAX_BITMAPS];
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int XBIT_ConvertBitSizeToClusterSize(int bit_size);

/*---------------------------------------------------------------------------*/
void XBIT_Init_data(void)
/*!<
  \Description: Initialize data structures.Called when xtvfs is initialized.
  \Parameters: 
  \Returns: None
\*---------------------------------------------------------------------------*/
{
	memset(bitmaps,0,sizeof(bitmaps));
	memset(bitmaps_size,0,sizeof(bitmaps_size));
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS XBIT_Init(int ppartno)
/*!<
  \Description: call XtvfsClusterBufferInit which enables allocation of bitmaps
  \Parameters: 
  \Returns: XTVFS_SUCCEED
\*---------------------------------------------------------------------------*/
{
   	XTVFSSTATUS stat = XTVFS_SUCCEED;
	XDEBUG_DEFINE_FUNC(XBIT_Init);

	XDEBUG_LOW_REPORT_0(0u, "XTVFS::XBIT_Init started. ");

    /*This routine must be called before XBIT function because it's allowed 
      the allocation and free to be executed succesfully.Demand of ClusterBuffer*/
    stat = XtvfsClusterBufferInit(ppartno);

	XDEBUG_LOW_REPORT_1(0u, "XTVFS::XBIT_Init Ended. stat = 0x%x ", stat);
    return stat;
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS XBIT_InitBitMap(int ppartno,int size,int *handle)
/*!<
  \Description: Create and init bitmap
  \Parameters: 
      \- in:   ppartno :  Physical partition number
      \- in:   size :     size of bitmap in bits
      \- out:  handle     handle for user future requests

  \Returns: XTVFS_ERROR if allocation/init failed,otherwise XTVFS_SUCCEED
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XBIT_InitBitMap) /* automatically added */ 
   	XTVFSSTATUS stat          = XTVFS_SUCCEED;
    int         i             = 0;
    int         size_clusters = 0;

#ifdef DEBUG
	XDBG_Printf ("XTVFS::XBIT_InitBitMap started. size = %d \n",size);
#endif
    
    stat = XBIT_Init(ppartno);
        
    if(XTVFS_SUCCEED == stat){
        /*Search for free place*/
        for(i = 0 ; i < MAX_BITMAPS ; i++){
            /*If free place */ 
            if(0 == bitmaps[ppartno][i]){
                /*allocate bitmap*/
                size_clusters = XBIT_ConvertBitSizeToClusterSize(size);
                bitmaps[ppartno][i] = (unsigned char *)XtvfsGetClusterBuffer(ppartno,size_clusters) ; 
				if(!bitmaps[ppartno][i]){
					stat = XTVFS_E_NO_MEM;
					XDEBUG_ERROR_1(0u,"XTVFS::XBIT_InitBitMap : no RAM :XtvfsGetClusterBuffer failed!!!!. size_clusters = %d", size_clusters);
					break;
				}
                bitmaps_size[ppartno][i] = size;
                /*initalize bit map with all ones.The bitmap size is always multiplication of 8*/
                memset(bitmaps[ppartno][i], 0xFF, (size + 7) / 8);
                
#ifdef DEBUG
				/*print allocation*/
	            XDBG_Printf ("XTVFS::XBIT_InitBitMap Allocation done. pointer = 0x%x, allocated size(in bits) = %d \n",
								bitmaps[ppartno][i],size_clusters*(CLUSTER_MINUS_1+1));
#endif
                
				/*Set value of handle according to sucess/failure of allocation*/
                *handle = (bitmaps[ppartno][i]) ? ppartno*MAX_BITMAPS +i : BAD_XBIT_HANDLE;
                 
                break;
            }
        }
        /*set value to return variable. If i == XTVFS_E_NO_MEM no bitmap is vailable */
		if(i >= MAX_BITMAPS){
			stat = XTVFS_E_NO_MEM;
			XDEBUG_ERROR_2(0u,"XTVFS::XBIT_InitBitMap : no RAM !!!!. size = %d,stat = %d",size,stat);
		}
    }

	
#ifdef DEBUG
	XDBG_Printf ("XTVFS::XBIT_InitBitMap Ended. size = %d,ppartno = %d , handle = %d ,stat = %d\n",size,ppartno,*handle,stat);
#endif

    set_errno(stat);
    return stat;
}

/*---------------------------------------------------------------------------*/
void XBIT_FreeBitMap(void)
/*!<
  \Description: free XBIT bitmap resources 
\*---------------------------------------------------------------------------*/
{
	memset(bitmaps, 0, sizeof(bitmaps));
	memset(bitmaps_size, 0, sizeof(bitmaps_size));
}
static XTVFSSTATUS XBIT_CheckParam(int ppartno,int internal_handle,int idx,int size)
{
	XDEBUG_DEFINE_FUNC(XBIT_CheckParam) /* automatically added */ 
   	XTVFSSTATUS stat       = XTVFS_SUCCEED;

    /*check validity */
    if((internal_handle < 0) || (!bitmaps[ppartno][internal_handle])){
	    XDEBUG_ERROR_3(0u,"XTVFS::XBIT_Set Wrong parameter !!!!!. internal_handle = %d, idx = %d , size = %d ",internal_handle,idx,size);
        stat = XTVFS_ERROR;
       	set_errno(stat);
		assert(0);
        return stat;
    }
    /*check validity of index*/
    if((idx + size - 1 > bitmaps_size[ppartno][internal_handle]) || (idx < 0)){
	    XDEBUG_ERROR_2(0u,"XTVFS::XBIT_Set given idx(= %d) with size is not valid. bitmap size(= %d) !!!!!  ",
			idx, bitmaps_size[ppartno][internal_handle]);
        stat = XTVFS_ERROR;
        set_errno(stat);
    }
        return stat;
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS XBIT_SetRun1(int handle,int idx,int size)
/*!<
  \Description: Set value to 1 in the range, from idx to idx + size -1  of the bitmap represented by the handle.
  \Precondition: idx and size should be multiple of 8.
  \Parameters: 
      \- in:   handle :     handle of the bitmap
      \- in:   idx        index in the bitmap
      \- in:   size        number of bits to be set

  \Returns: XTVFS_ERROR if handle or idx not valid, otherwise XTVFS_SUCCEED
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XBIT_SetRun1) /* automatically added */ 
   	XTVFSSTATUS stat       = XTVFS_SUCCEED;
    int         byte_index = 0 ;
	int         ppartno    = XBIT_HANDLE_TO_PPARTNO(handle);
	int         internal_handle = XBIT_INTERNAL_HANDLE(handle);

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf ("XTVFS::XBIT_SetRun1 started. handle = %d, idx = %d , size = %d\n",handle,idx,size);
#endif
    /*check validity */
	{	stat = XBIT_CheckParam(ppartno,internal_handle, idx, size);
		if(!stat && ((size % 8) || (!size) || (idx % 8))){
			stat = XTVFS_ERROR;
			set_errno(stat);
		}
		if(stat){
			XDEBUG_ERROR_4(0u,"XTVFS::XBIT_Set Wrong parameter !!!!!. handle = %d,internal_handle = %d, idx = %d , size = %d ",handle,internal_handle,idx,size);
			return stat;
	}	}	
	
    
    /* set the value in the bitmap*/
    byte_index = idx / 8;
	memset((bitmaps[ppartno][internal_handle] + byte_index), 0xFF, size/8);

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf ("XTVFS::XBIT_SetRun1 Ended. handle = %d,internal_handle = %d,, idx = %d , size = %d , stat = %d\n",handle,internal_handle,idx,size,stat);
#endif

    set_errno(stat);
    return stat;
}


/*---------------------------------------------------------------------------*/
XTVFSSTATUS XBIT_Set(int handle,int idx,int value)
/*!<
  \Description: Set value in the given idx of the bitmap represented by the handle.
  \Parameters: 
      \- in:   handle :     handle of the bitmap
      \- in:   idx        index in the bitmap
      \- in:   value        value to be set

  \Returns: XTVFS_ERROR if handle or index not valid, otherwise XTVFS_SUCCEED
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XBIT_Set) /* automatically added */ 
   	XTVFSSTATUS stat       = XTVFS_SUCCEED;
    int         byte_index = 0 ;
    int         byte_value = 0 ;
    int         comp_value = 0;
	int         internal_handle = XBIT_INTERNAL_HANDLE(handle);
	int         ppartno    = XBIT_HANDLE_TO_PPARTNO(handle);

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf ("XTVFS::XBIT_Set started. handle = %d, idx = %d , value = %d\n",handle,idx,value);
#endif
	{	stat = XBIT_CheckParam(ppartno,internal_handle, idx, 1);
		if(stat){
			XDEBUG_ERROR_3(0u,"XTVFS::XBIT_Set Wrong parameter !!!!!. handle = %d, idx = %d , value = %d ",handle,idx,value);
			return stat;
	}	}
    
    /* set the value in the bitmap*/
    byte_index = idx / 8;
    byte_value = *(bitmaps[ppartno][internal_handle] + byte_index);
    comp_value  = 1 << (idx % 8);
    *(bitmaps[ppartno][internal_handle] + byte_index) = (value)? (byte_value | comp_value) : (byte_value & ~comp_value);


#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf ("XTVFS::XBIT_Set Ended. handle = %d, idx = %d , value = %d , stat = %d\n",handle,idx,value,stat);
#endif

    set_errno(stat);
    return stat;
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS XBIT_Get(int handle,int idx,int *value)
/*!<
  \Description: return value stored in the given index of the relevant bitmap
  \Parameters: 
      \- in:   handle :     handle of the bitmap
      \- in:   idx        index in the bitmap
      \- out:  value        returned value
  \Returns: XTVFS_ERROR if handle or index not valid, otherwise XTVFS_SUCCEED
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XBIT_Get) /* automatically added */ 
   	XTVFSSTATUS stat = XTVFS_SUCCEED;
    int byte_index		= 0 ;
    int byte_value		= 0 ;
	int internal_handle = XBIT_INTERNAL_HANDLE(handle);
	int ppartno         = XBIT_HANDLE_TO_PPARTNO(handle);

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf ("XTVFS::XBIT_Get started. handle = %d, idx = %d  \n",handle,idx);
#endif

    /*check validity */
	{	stat = XBIT_CheckParam(ppartno,internal_handle, idx, 1);
		if(stat){
			XDEBUG_ERROR_3(0u,"XTVFS::XBIT_Get Wrong parameter !!!!!. handle = %d, idx = %d , value = %p ",handle,idx,value);
			return stat;
	}	}

    /* get the value FROM the bitmap*/
    byte_index = idx / 8;
    byte_value = *(bitmaps[ppartno][internal_handle]+byte_index);
    *value = (byte_value >> (idx % 8)) & 1 ;
     
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf ("XTVFS::XBIT_Get Ended. handle = %d, idx = %d , value = %d , stat = %d\n",handle,idx,*value,stat);
#endif

    set_errno(stat);
    return stat;
}
/*---------------------------------------------------------------------------*/
XTVFSSTATUS XBIT_Free(int handle)
/*!<
  \Description: Free the bitmap
  \Parameters: 
      \- in:  handle     handle of bitmap

  \Returns:  XTVFS_SUCCEED
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XBIT_Free) /* automatically added */ 
   	XTVFSSTATUS stat          = XTVFS_SUCCEED;
    int         size_clusters = 0;
	int         ppartno    = XBIT_HANDLE_TO_PPARTNO(handle);
	int         internal_handle = XBIT_INTERNAL_HANDLE(handle);

#ifdef DEBUG
	XDBG_Printf ("XTVFS::XBIT_Free started. handle = %d   \n",handle);
#endif

    /*check validity */
    if((handle < 0) ){
	    XDEBUG_ERROR_1(0u,"XTVFS::XBIT_Free Wrong handle parameter !!!!!. handle = %d  ",handle);
        stat = XTVFS_ERROR;
        set_errno(stat);
        return stat;
    }
    /*calc the size in clusters*/
    size_clusters = XBIT_ConvertBitSizeToClusterSize(bitmaps_size[ppartno][internal_handle]);
    /*Free data area*/
    XtvfsFreeClusterBuffer(ppartno,(void*)bitmaps[ppartno][internal_handle],size_clusters);
    /*reset bitmap values */
    bitmaps[ppartno][internal_handle] = 0;
    bitmaps_size[ppartno][internal_handle] = 0;
    
#ifdef DEBUG
	XDBG_Printf ("XTVFS::XBIT_Free Ended. handle = %d ,size = %d,stat = %d  \n",handle,size_clusters,stat);
#endif

    set_errno(stat);
    return stat;
}
/*---------------------------------------------------------------------------*/
XTVFSSTATUS XBIT_GetContinuousRange(int handle,int idx,int value, int boundary, int *size)
/*!<
  \Description: return the number of continuous bits which has the given value from the
                given index and forward or backward in direction of boundary and not farther then boundary 
  \Parameters: 
      \- in:   handle :     handle of the bitmap
      \- in:   idx        index in the bitmap
      \- in:   value        value of continuous bits to be look for
	  \- in:   boundary   if boundary>= 0 -	boundary to which to check
							if boundary > index - check in increasing direction
							if boundary < index - check in decreasing direction
						  if boundary < 0, - check in increasing direction till EOF
      \- out:  size         the size of continuous bits which has the given value
  \Returns: XTVFS_ERROR if handle or index not valid, otherwise XTVFS_SUCCEED
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XBIT_GetContinuousRange) /* automatically added */ 
   	XTVFSSTATUS stat         = XTVFS_SUCCEED;
    int         get_value    = value;
    int         byte_index   = 0;
    int         byte_value   = 0;
    int         tmp_index    = idx;
	int			direction;
	int         internal_handle = XBIT_INTERNAL_HANDLE(handle);
	int         ppartno    = XBIT_HANDLE_TO_PPARTNO(handle);

#ifdef DEBUG
	XDBG_Printf ("XTVFS::XBIT_GetContinuousRange Started. handle = %d, idx = %d ,value = %d, boundary = %d \n",
		handle,idx,value, boundary);
#endif
    /*check validity */
    if((handle < 0) || (!bitmaps[ppartno][internal_handle])){
	    XDEBUG_ERROR_2(0u,"XTVFS::XBIT_GetContinuousRange Wrong parameter !!!!!. handle = %d, idx = %d  ",handle,idx);
        stat = XTVFS_ERROR;
        set_errno(stat);
		assert(!((!bitmaps[ppartno][internal_handle]) || (handle < 0)));
        return stat;
    }
    /*check validity of index*/
    if((idx > bitmaps_size[ppartno][internal_handle]) || (idx < 0)){
	    XDEBUG_ERROR_2(0u,"XTVFS::XBIT_GetContinuousRange given idx(= %d) is not valid. bitmap size(= %d) !!!!!  ",idx,bitmaps_size[ppartno][internal_handle]);
        stat = XTVFS_ERROR;
        set_errno(stat);
		assert(!((idx > bitmaps_size[ppartno][internal_handle]) || (idx < 0)));
        return stat;
    }
	/* calculate real up boundary */
	if((boundary < 0) || (boundary > bitmaps_size[ppartno][internal_handle])){
		boundary = bitmaps_size[ppartno][internal_handle];
	}
	if(idx < boundary) {
		direction = 1;
	} else {
		direction = -1;
	}
    /*reset counter */
    *size = 0;
    /*calculate the size until end of value or end of bitmask */
    while((get_value == value) && (boundary - tmp_index) * direction > 0){
        /* get the value FROM the bitmap*/
        byte_index = tmp_index / 8;
        byte_value = *(bitmaps[ppartno][internal_handle]+byte_index);
        get_value = (byte_value >> (tmp_index % 8)) & 1 ;
        /*if the first/last doesn't equal dont increment*/
        *size = (get_value == value) ?  *size+1 : *size ;
        tmp_index += direction;
    }


#ifdef DEBUG
	XDBG_Printf ("XTVFS::XBIT_GetContinuousRange Ended. handle = %d, idx = %d ,value = %d , size = %d,stat = %d \n",handle,idx,value,*size,stat);
#endif

    set_errno(stat);
    return stat;

}

/*---------------------------------------------------------------------------*/
static int XBIT_ConvertBitSizeToClusterSize(int bit_size)
/*!<
  \Description: convert the size in bit to size in clusters
  \Parameters: 
      \- in:   bit_size :   size in bits

  \Returns: XTVFS_SUCCEED
\*---------------------------------------------------------------------------*/
{
     int size = bit_size + CLUSTER_MINUS_1;
     return size /(CLUSTER_MINUS_1 + 1);
}



