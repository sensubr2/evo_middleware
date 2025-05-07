/*****************************************************************************
*  Copyright (c) 2013  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : CORE
*  Task/Module Name         : MH.SI
*  File Name                : mhsi_qc_binxml_filters.h
*  Author                   : Shreyas R
*  Originated               : 25/06/13
*
******************************************************************************/
#ifndef __INC_BINXML_FILTERS__
#define __INC_BINXML_FILTERS__

/*! \file mhsi_qc_binxml_filters.h
 *  \brief  Header file for MH.SI QC operations related to filtering on Binxml data.It exposes all
 *          the data structures and functions used for the above stated purpose.
 */

/******************************************************************************
##############################################################
#                                 Defines of MHSI.                             #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_qc_binxml_filters
  * @{
  */

#define MHSI_QC_IS_CONTENT_BINXML_FILTER(a)     ((MHSI_API_IN_PARAM_TYPE_I_EVENT_IS_ADULT == (a)))

/*!
 *  @brief  Check if a filter is binxml type.
 */
#define MHSI_QC_IS_BINXML_FILTER(a)             ((MHSI_QC_IS_CONTENT_BINXML_FILTER(a)))


/*!
 *  @brief  Types of binxml data on which filtering is suported.
 */
typedef enum MHSI_QC_BINXML_FILTER_OBJECT_TYPE_TAG
{
    MHSI_QC_BINXML_FILTER_OBJECT_TYPE_START = 0,
    MHSI_QC_BINXML_FILTER_OBJECT_TYPE_SERVICE,
    MHSI_QC_BINXML_FILTER_OBJECT_TYPE_EVENT,
    MHSI_QC_BINXML_FILTER_OBJECT_TYPE_CONTENT,
    MHSI_QC_BINXML_FILTER_OBJECT_TYPE_END,
}MHSI_QC_BINXML_FILTER_OBJECT_TYPE;



/*******************************************************************************
* Function Name: MHSI_QC_BinxmlFilter_MatchFilters
*******************************************************************************/
/*!
* @brief
*
* @param[in] binxml_fields_type
* @param[] decoded_fields
* @param[] param_list
* @param[] is_match
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*            MHSI_INT_STATUS_NOT_OK - Otherwise.
*******************************************************************************/
MHSI_INT_STATUS MHSI_QC_BinxmlFilter_MatchFilters(MHSI_QC_BINXML_FILTER_OBJECT_TYPE  object_type,
                                                  const void                        *decoded_fields,
                                                  MHSI_QC_IN_PARAM_BAG_LIST         *param_list,
                                                  bool                              *is_match);

/*******************************************************************************
* Function Name: MHSI_QC_BinxmlFilter_IsBinxmlFilterSet
*******************************************************************************/
/*!
* @brief
*
* @param[in] filter_type
* @param[] param_list
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
bool MHSI_QC_BinxmlFilter_IsBinxmlFilterSet(MHSI_QC_BINXML_FILTER_OBJECT_TYPE filter_type,
                                            const MHSI_QC_IN_PARAM_BAG_LIST        *param_list);

/*! @} */


#endif /* __INC_BINXML_FILTERS__ */

