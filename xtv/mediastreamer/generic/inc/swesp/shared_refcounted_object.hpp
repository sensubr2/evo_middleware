/*
  Copyright (C) 2020  : Synamedia Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in Synamedia Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Base class for Shared Reference Counted Objects. See CPP for more
            information.
  ===========================================================================


\*****************************************************************************/

#ifndef SHARED_REFCOUNTED_OBJECT_H
#define SHARED_REFCOUNTED_OBJECT_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "trace_association.hpp"

#ifdef __cplusplus
extern "C" {
#endif
#include "xdebug.h" /* Needed for XDEBUG_CONFIG_COMPILE_LEVEL, can cause segmentation fault without it because size of class can change depending on header include */
#include "ms_types.h"
#ifdef __cplusplus
}
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifdef __cplusplus

namespace MSCPP
{

/***************************************************************************** \
  \Class
\*****************************************************************************/
class SHARED_REFCOUNTED_OBJECT : public TRACE_ASSOCIATION, private virtual NonCopyable
{
    public:
        SHARED_REFCOUNTED_OBJECT(_in_ TRACE_ASSOCIATION *p_parent);
        virtual ~SHARED_REFCOUNTED_OBJECT();

/*===========================================================================*/
        uint32_t GetRefCount();
/*!<
  \Description: Returns number of ITEMs (XCONNECTIONs) referencing (i.e.
                sharing) this instance of object
  \Parameters:
  \Returns: number of ITEMs sharing this object
\*===========================================================================*/

/*===========================================================================*/
        void IncrementRefCount();
/*!<
  \Description: Increment the reference count by 1
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
        void DecrementRefCount();
/*!<
  \Description: Decrement the reference count by 1
  \Parameters:
  \Returns:
\*===========================================================================*/


    protected:


    private:
        /* Number of ITEMs sharing/referencing this object */
        uint32_t m_reference_count;
};

}

#endif /* __cplusplus */
#endif /* SHARED_REFCOUNTED_OBJECT_H */

