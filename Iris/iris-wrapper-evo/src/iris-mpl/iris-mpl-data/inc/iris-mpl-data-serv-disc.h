/*****************************************************************************
 *  Copyright (c) 2020  : SYNAMEDIA
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in SYNAMEDIA Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  iris-mpl
 *  Task/Module Name    :  inc
 *  File Name           :  iris-mpl-data-serv-disc.h
 *  Author              :
 *  Originated          :
 *  Description         :
 *
 */

#ifndef IRIS_MPL_DATA_SER_DIS_H_
#define IRIS_MPL_DATA_SER_DIS_H_

/******************************************************************************
 *  *  INCLUDES                                                                  *
 *   ******************************************************************************/
//#include "fusionsafec.h"        /* For errno_t, EOK, memset_s */

#include "iris-impl-types.h"
#include "iris-mpl-data-internal.h"
#include "iris-mpl-data-enqutils.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

typedef void (*IRIS_MPL_NIT_UPDATE_LISTENER)(void);
typedef void (*IRIS_MPL_LISTENER)(void);

#define BIT_VERSION_MASK                      (0x1F)
#define TABLE_ID_AND_SECTION_LENGTH_BYTES     (3)
#define min(x,y) (((x)<(y))?(x):(y))

#define IRIS_MPL_SI_MALLOC(size,ptr)    IRIS_MPL_AllocateMemory(size,ptr)
#define IRIS_MPL_SI_FREE(free_pointer)  IRIS_MPL_FreeMemory(free_pointer)



typedef struct
{
    uint16_t  transport_stream_id;
    uint16_t  original_network_id;
    uint16_t  end_of_ts_descriptor;
} IRIS_MPL_TRANSPORT_HEADER;

typedef struct
{
    uint16_t  end_of_section;
    uint16_t  subtable_id;
    uint16_t  end_of_network_info;
} IRIS_MPL_NIT_HEADER;

typedef enum _IRIS_MPL_TABLE_TYPE
{
    E_IRIS_MPL_TABLE_TYPE_PMT,
    E_IRIS_MPL_TABLE_TYPE_SDT_A,
    E_IRIS_MPL_TABLE_TYPE_SDT_O,
    E_IRIS_MPL_TABLE_TYPE_NIT,
    E_IRIS_MPL_TABLE_TYPE_LAST
}IRIS_MPL_TABLE_TYPE;

typedef struct _IRIS_MPL_DATA_DISC_TABLE_REGISTRATION
{
    IRIS_MPL_TABLE_TYPE table_type;
    IRIS_MPL_LISTENER nit_listener;
}IRIS_MPL_DATA_DISC_TABLE_REGISTRATION;

/*****************************************************************************
 *  Function Name : IRIS_IMPL_AllocateMemory
 ****************************************************************************/
 /*!
 *  \brief          Allocate memory
 *
 *
 *  \return         IRIS_IMPL_STATUS_OK - Runlevel request is successful
 *                  IRIS_IMPL_STATUS_FAILED - in case of any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_AllocateMemory(uint32_t size, void **ptr);

/*****************************************************************************
 *  Function Name : IRIS_IMPL_FreeMemory
 ****************************************************************************/
 /*!
 *  \brief          To free the memory
 *
 *
 *  \return         IRIS_IMPL_STATUS_OK - Runlevel request is successful
 *                  IRIS_IMPL_STATUS_FAILED - in case of any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_FreeMemory (void *ptr);

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_Register_NIT_Updates
 ****************************************************************************/
 /*!
 *  \brief          Register NIT updates callbacks
 *
 *
 *  \return         IRIS_IMPL_STATUS_OK - Runlevel request is successful
 *                  IRIS_IMPL_STATUS_FAILED - in case of any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS  IRIS_MPL_DATA_Register_NIT_Updates(void);

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_UnRegister_NIT_UpdateListener
 ****************************************************************************/
 /*!
 *  \brief          Unregister the NIT Listener for test
 *
 *
 *  \return         IRIS_IMPL_STATUS_OK - Runlevel request is successful
 *                 IRIS_IMPL_STATUS_FAILED - in case of any errors
 *
 *****************************************************************************/
void  IRIS_MPL_DATA_UnRegister_NIT_UpdateListener(void);

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_Register_NIT_UpdateListener
 ****************************************************************************/
 /*!
 *  \brief          Update NIT Listener for test
 *
 *
 *  \return         IRIS_IMPL_STATUS_OK - Runlevel request is successful
 *                  IRIS_IMPL_STATUS_FAILED - in case of any errors
 *
 *****************************************************************************/
void  IRIS_MPL_DATA_Register_NIT_UpdateListener(IRIS_MPL_NIT_UPDATE_LISTENER Nit_Update_Listener);

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_DATA_NIT_NQ_ExtractTransportStreamHeader
 *  Description   : It extracts transport stream header form section data.
 *
 *  Parameters    : IN uint8_t *section,
 *                  OUT uint16_t *bits_processed
 *                  OUT IRIS_IMPL_TRANSPORT_HEADER *ts_head
 *
 *  Changes       : uint16_t *bits_processed Pointer to the number of
 *                  bits processed from array
 *  Returns       : void
 ******************************************************************************/
void IRIS_MPL_DATA_NIT_NQ_ExtractTransportStreamHeader( uint8_t *section, uint16_t *bits_processed,
                                                    IRIS_MPL_TRANSPORT_HEADER *ts_head);

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_DATA_NIT_NQ_ExtractNITHeader
 *  Description   : It extracts NIT header form section data.
 *
 *  Parameters    : IN uint8_t *section,
 *                  OUT uint16_t *bits_processed
 *                  OUT IRIS_IMPL_NIT_HEADER *nit_head
 *
 *  Changes       : uint16_t *bits_processed Pointer to the number of
 *                  bits processed from array
 *  Returns       : void
 ******************************************************************************/
void IRIS_MPL_DATA_NIT_NQ_ExtractNITHeader(uint8_t *section,
                                       uint16_t *bits_processed,
                                       IRIS_MPL_NIT_HEADER *nit_head);

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_DATA_NIT_NQ_ExtractNITVersion
 *  Description   : It extracts NIT version form section data.
 *
 *  Parameters    : IN uint8_t *section,
 *                  OUT uint16_t *bits_processed
 *                  OUT uint8_t *nit_version_number
 *
 *  Changes       : uint16_t *bits_processed Pointer to the number of
 *                  bits processed from array
 *  Returns       : void
 ******************************************************************************/
void IRIS_MPL_DATA_NIT_NQ_ExtractNITVersion(uint8_t *section,
                                        uint16_t *bits_processed,
                                        uint8_t *nit_version_number);

#ifdef __cplusplus
}
#endif
#endif
