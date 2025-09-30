/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSE
*  Task/Module Name    :
*  File Name           : gse.h
*  Author              : Felix J/Chethan R
*  Originated          :
*
*  Description         : Interface of the GSE Engine
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef _GSA_PARAMMGR_H_
#define _GSA_PARAMMGR_H_

#include "gsa_util.h"

#define GSA_PARAMETER_BAG_INVALID   (0xFFFFFFFF)

GSA_BASIC_STATUS GSA_PARAMMGR_Init(void);
GSA_BASIC_STATUS GSA_PARAMMGR_Term(void);

/*******************************************************************************
*
*  Function Name : GSA_PARAMMGR_ParameterBagCreate
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PARAMMGR_ParameterBagCreate(__OUT__ GSA_PARAMETER_BAG *param_bag, __IN__  GSA_PARAMBAG_TYPE parambag_type);


/*******************************************************************************
*
*  Function Name : GSA_PARAMMGR_ParameterBagSetParameter
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PARAMMGR_ParameterBagSetParameter( __IN__ GSA_PARAMETER_BAG param_bag,
                                                        __IN__ GSA_PARAMETER_BAG_PARAMETER *param,
                                                        __IN__ uint32_t num_of_params );



/*******************************************************************************
*
*  Function Name : GSA_PARAMMGR_ParameterBagGetParameter
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PARAMMGR_ParameterBagGetParameter( __IN__  GSA_PARAMETER_BAG param_bag,
                                                        __OUT__ GSA_PARAMETER_BAG_PARAMETER *param,
                                                        __IN__  uint32_t num_of_params);


/*******************************************************************************
*
*  Function Name : GSA_PARAMMGR_CopyParamBag
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PARAMMGR_CopyParamBag( __OUT__ GSA_PARAMETER_BAG *dest_param,
                                            __IN__  GSA_PARAMETER_BAG source_param_bag );


/*******************************************************************************
*
*  Function Name : GSA_PARAMMGR_ParameterBagDestroy
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PARAMMGR_ParameterBagDestroy(__IN__ GSA_PARAMETER_BAG param_bag);


/*******************************************************************************
*
*  Function Name : GSA_PARAMMGR_GetSourceCriteriaSet
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/

GSA_BASIC_STATUS GSA_PARAMMGR_GetCriteriaTypesSourcesSet( GSA_PARAMETER_BAG param_handle,
                                                          GSA_SEARCH_SOURCE_MASK source_mask,
                                                          GSA_PARAM_TYPE_AND_SOURCE *type_sources,
                                                          uint32_t *num_type_source );

GSA_BASIC_STATUS GSA_PARAMMGR_GetSource( GSA_PARAMETER_BAG param_handle,
                                         uint32_t *source );

GSA_BASIC_STATUS GSA_PARAMMGR_GetCriteriaCount( GSA_PARAMETER_BAG param_handle,
                                                GSA_SEARCH_SOURCE source,
                                                uint32_t *num_of_criteria);

GSA_BASIC_STATUS GSA_PARAMMGR_CreateSyncSem( void );

GSA_BASIC_STATUS GSA_PARAMMGR_ParameterBagDestroy(__IN__ GSA_PARAMETER_BAG param_bag);

GSA_BASIC_STATUS GSA_PARAMMGR_DestroySyncSem( void );

#endif
