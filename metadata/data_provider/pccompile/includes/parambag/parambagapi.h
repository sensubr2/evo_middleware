/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :  MH Core 
*  Task/Module Name    :  Param Bag
*  File Name                  :  parambagapi.h
*  Author                      :  Chandrashekar D kadlajji
*  Originated                 :  20/10/2010
*
*  Description                :  Prototypes of the api for MH Core Param Bag module
*
*****************************************************************************/


#ifndef _INCLUDE_API_PARAMBAG_H_DEFINED
#define _INCLUDE_API_PARAMBAG_H_DEFINED



/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/** @addtogroup general_definitions  */
/* @{ */


#define PARAMBAG_COMPONENT_ID                  (20)                /*! @brief The unique Component ID 
                                                                                              of Navigator */
#define PARAMBAG_ENGINE_INTERFACE_ID     (0x02)             /*! @brief The Interface ID with Engine */

#define PARAMBAG_INVALID_HANDLE               (0U)                /*! @brief Valud of Invalid Handle value
                                                                                               for all the handles defined by Navigator. */

/* @} */



/*! \file api_navigator.h
 *  \brief API for MH Core ParamBag module.*/

typedef PARAMBAG_ULONG PARAMBAG_PARAMETER_BAG;

typedef PARAMBAG_ULONG PARAMBAG_PARAM_TYPE;

/* @} */

/*****************************************************************************\
  \                                             Enumerations Section 
\*****************************************************************************/

 /*! \brief  parameter bag results */

 typedef enum  _parambag_api_status
 {
     PARAMBAG_STATUS_OK,
     PARAMBAG_STATUS_NOT_OK,
     PARAMBAG_STATUS_INVALID_PARAMS,
     PARAMBAG_STATUS_OUT_OF_RESOURCE,
     PARAMBAG_STATUS_FEATURE_NOT_SUPPORTED
 }PARAMBAG_API_STATUS;


 /*! @brief Enumeration listing the validity states of Parameter Bag Parameter */

 typedef enum _parambag_parameter_validity
 {
     PARAMBAG_PARAMETER_INVALID,      /*!< Parameter Invalid */
     PARAMBAG_PARAMETER_VALID         /*!< Parameter valid */
 }PARAMBAG_PARAMETER_VALIDITY;


/*! \brief  _PARAMBAG_param_type  */

typedef enum _parambag_param_datatype
{
    PARAMBAG_PARAM_DATATYPE_INT,
    PARAMBAG_PARAM_DATATYPE_STRING,
    PARAMBAG_PARAM_DATATYPE_AGGREGATE
} PARAMBAG_PARAM_DATATYPE;


/*****************************************************************************\
  \                                             Enumerations Section End
\*****************************************************************************/


  /*****************************************************************************\
   \                                          Structures/Unions section Begin
 \*****************************************************************************/


/*! \brief  string type of data  */
typedef struct _parambag_string_data
{
    PARAMBAG_UBYTE   *string;
    PARAMBAG_ULONG  string_len;
}PARAMBAG_STRING_DATA;


/*! \brief  structure type of data  */
typedef struct _PARAMBAG_aggregate_data
{
    void    *data;
    PARAMBAG_ULONG data_len;
}PARAMBAG_AGGREGATE_DATA;


/*! \brief  parameter bag  */
typedef struct _parambag_bag_parameter
{
    PARAMBAG_PARAM_TYPE type;
    PARAMBAG_PARAM_DATATYPE data_type;
    PARAMBAG_PARAMETER_VALIDITY validity;   /*!< @brief Parameter validity.
                                                        This is used to signal the client
                                                        whether the Parameter is valid or not after
                                                        #PARAMBAG_API_ParameterBagGetParameter API call. */
    union
    {
        PARAMBAG_ULONG int_value;
        PARAMBAG_STRING_DATA string_data;
        PARAMBAG_AGGREGATE_DATA aggr_data;
    }data;
}PARAMBAG_BAG_PARAMETER;


  /*****************************************************************************\
   \                                          Structures/Unions section End
 \*****************************************************************************/


 /**************
 *  Protos    *
 **************/



 /*---------------------------------------------------------------------------------
                               Parameter Bag APIs
 ----------------------------------------------------------------------------------*/

  

/******************************************************************************
*
*  Function Name : PARAMBAG_ParameterBagCreate
*
******************************************************************************/
 /*!
  *   \brief Creates a Parameter Bag.
  *
  *          This API is used to create a Parameter Bag for specifying various
  *          parameters for the discovery/browse/search session. A handle to the
  *          bag is retuned on successful execution of the API.
  *
  *
  *   \param[out] pParam_bag Pointer to the Parameter Bag handle which is set by NAVIGATOR.
  *
  *   \return #PARAMBAG_STATUS_OK on successful execution.
  *   \return Other #PARAMBAG_STATUS_NOT_OK value if an error occured.
  *   \return #PARAMBAG_STATUS_INVALID_PARAMS, invalid parameters
  *
 ******************************************************************************/
PARAMBAG_API_STATUS PARAMBAG_API_Create
                                                              (PARAMBAG_OUT PARAMBAG_PARAMETER_BAG *param_bag);

 /******************************************************************************
*
*  Function Name : NAVIGATOR_ParameterBagSetParameter
*
******************************************************************************/
/*!
  *  \brief Sets the required parameters to the Parameter Bag.
  *
  *         This API is used to set parameters in a Parameter Bag by passing
  *         an array of parameters. All required parameters could be either
  *         set in one call or multiple calls to this API.
  *
  *
  *  \param[in] param_bag The handle to the parameter bag to which the parameters need to be set.
  *  \param[in] pParam_arr Array of parameters that need to be set in the Param Bag.
  *  \param[in] num_of_params Number of elements in the parameter array.
  *
  *  \return #PARAMBAG_STATUS_OK on successful execution.
  *  \return Other #PARAMBAG_STATUS_NOT_OK value if an error occured.
  *  \return #PARAMBAG_STATUS_INVALID_PARAMS, invalid parameters
  *
 ******************************************************************************/
 PARAMBAG_API_STATUS PARAMBAG_API_SetParameter
                                                      ( PARAMBAG_IN PARAMBAG_PARAMETER_BAG param_bag,
                                                        PARAMBAG_IN PARAMBAG_BAG_PARAMETER *pParam,
                                                        PARAMBAG_IN PARAMBAG_ULONG num_of_params );

 /******************************************************************************
*
*  Function Name : NAVIGATOR_ParameterBagGetParameter
*
******************************************************************************/
/*!
  *  \brief Retrieves the required parameters from the parameter bag.
  *
  *         This API can be used to retrieve values of the required parameters
  *         in a Parameter Bag. Validity of each Parameter requested is modified
  *         by NAVIGATOR to reflect the presence or absence of the parameter in
  *         the bag.
  *         This can be used when Navigator module sends parameter bag to Application.
  *         Currently this is API is not mandatory to use, kept for future use.
  *
  *  \param[in] param_bag The handle to the parameter bag from which the parameter
  *                       values need to be read.
  *  \param[out] pParam_arr Array of parameter through which the corresponding values will be
  *                         with the validity of each parameter.
  *  \param[in] num_of_params Number of parameters in the given array
  *
  *  \return #PARAMBAG_STATUS_OK on successful execution.
  *  \return Other #PARAMBAG_STATUS_NOT_OK value if an error occured.
  *  \return #PARAMBAG_STATUS_INVALID_PARAMS, invalid parameters
  *
 ******************************************************************************/
PARAMBAG_API_STATUS PARAMBAG_API_GetParameter
                                            (  PARAMBAG_IN        PARAMBAG_PARAMETER_BAG param_bag,
                                               PARAMBAG_IN_OUT PARAMBAG_BAG_PARAMETER *pParam,
                                               PARAMBAG_IN        PARAMBAG_ULONG num_of_params);

/*******************************************************************************
*
*  Function Name : NAVIGATOR_API_ParameterBagGetParameterCount
*
******************************************************************************/
/*!
*  \brief  - This function is used to get the number of paramters set in the given paramter bag. 
*
*  \param[in] param_bag - unique handle to the param bag for which the parameter count needs
*                                      to be retrieved. 
*  \param[in] num_of_params - address where the retrieved count needs to be stored. 
*
*  \return   NAV_STATUS_OK - If succesful in retriving the count.
*               NAV_STATUS_INVALID_PARAMS - If input parameter is NULL. 
*
******************************************************************************/

PARAMBAG_API_STATUS PARAMBAG_API_GetParameterCount
                                                       (  PARAMBAG_PARAMETER_BAG param_bag,
                                                          PARAMBAG_USHORT *num_of_params);

/*******************************************************************************
*
*  Function Name : NAVIGATOR_API_ParameterBagGetParameter
*
******************************************************************************/
/*!
*  \brief   - This API is used to copy a parameter to a specified destination parameter bag. 
*
*  \param[in] source_param_bag - unique handle to the source param bag. 
*  \param[in] dest_param_bag - address to the destination param bag. 
*
*  \return NAV_STATUS_OK - If succesful in deleting the parameter bag. 
*             NAV_STATUS_INVALID_PARAMS - If input parameter is NULL. 
*
******************************************************************************/

PARAMBAG_API_STATUS PARAMBAG_API_CopyParamBag
                                                        ( PARAMBAG_OUT PARAMBAG_PARAMETER_BAG *dest_param_bag,
                                                           PARAMBAG_IN  PARAMBAG_PARAMETER_BAG source_param_bag );

 /******************************************************************************
 *
 *  Function Name : NAVIGATOR_DestroyParamBag
 *
 ******************************************************************************/
 /*!
  *   \brief Destroys a parameter bag.
  *
  *          This API is used to destroy a previously created parameter bag. It
  *          should not be called before invoking a search or auto-complete operation.
  *
  *
  *   \param[in] param_bag  Handle to the created param bag.
  *
  *   \return #PARAMBAG_STATUS_OK on successful execution.
  *   \return Other #PARAMBAG_STATUS_NOT_OK value if an error occured.
  *   \return #PARAMBAG_STATUS_INVALID_PARAMS, invalid parameters
  *
 ******************************************************************************/
PARAMBAG_API_STATUS PARAMBAG_API_ParameterBagDestroy
                                                                 (PARAMBAG_IN PARAMBAG_PARAMETER_BAG param_bag);


 #endif
