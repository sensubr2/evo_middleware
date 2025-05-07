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
*  Project Name        :  DV3D
*  Task/Module Name    :  DV3D
*  Description	       :  Base class to override all new, delete, new[], delete[]
*  File Name           :  membase.h
*  Author              :  Bonnie
*  Originated          :
*
******************************************************************************/


#ifndef __MEM_BASE_HXX__
#define __MEM_BASE_HXX__

#include  <cstring>

class MemBase
{
    private:
        static unsigned int totalAllocCnt;
        static unsigned int totalDeAllocCnt;

    public:
        /*New Operator Overloading*/
        static void* operator new(size_t size);

        /*Delete Operator Overloading*/
        static void operator delete(void* ptr);

        /*New array Operator Overloading*/
        static void* operator new[]( size_t size );

        /*Delete array Operator Overloading*/
        static void operator delete[]( void *p );
};


#endif /*!__MEM_BASE_HXX__*/

