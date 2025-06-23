/* ****************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  animagik
*  Task/Module Name    :  animagik
*  Description	       :  Internal basic data types for composite model Modules
*  File Name           :  abstractanim.hxx
*  Author              :  Uvaraja Pandian
*  Originated          :
*
******************************************************************************/


#ifndef __AX_BASE_HXX__
#define __AX_BASE_HXX__

#include "stdio.h"

class AXBase
{
    private:
        static AX_UINT32 totalAllocCnt;
        static AX_UINT32 totalDeAllocCnt;

    public:
        /*New Operator Overloading*/
        static void* operator new(size_t size);

        /*Delete Operator Overloading*/
        static void operator delete(void* ptr);

        /*New array Operator Overloading*/
        static void* operator new[]( size_t size );

        /*Delete array Operator Overloading*/
        static void operator delete[]( void *p );

        /*Allocate the memory*/    
        static void* heapAllocate(size_t size);

        /*Deallocate the memory*/    
        static void heapDeallocate( void *p );
        
};

#endif /*!__AX_BASE_HXX__*/

