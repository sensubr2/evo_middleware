/*
Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*
CORE DIAG file which lists the datatypes and return values of CoreDiag
*/

#ifndef CORE_DIAG_PARAMS_H
#define CORE_DIAG_PARAMS_H


#include "corediag_params.h"
#include "corediag_datatype.h"
/* param naming conventions
COREDIAG_API_PARAM_<I|U|B|S|I64|D>_<param_name>
param_name will optionally have 'i's for indicating indexes required for getting the param
*/

/** \addtogroup COREDIAG_PARAM_API
  * \
  */

#define PARAM_MAX_LENGTH                     (256)
#define COREDIAG_API_STRING_PARAM_MAX_LENGTH (256)
#define COREDIAG_API_HANDLE_INVALID_HANDLE   ( 0xFFFFFFFF )


/***********************  GENERIC RETURN STATUS       *************************/



/*! \brief This is a generic return status to indicate a success scenario in 
 *          the called API. It shall be returned only if no other appropriate  
 *          return status is applicable.
 */
#define COREDIAG_API_STATUS_OK                                ( 0x00000000 )

/*! \brief This is a generic return status to indicate an erroneouse scenario
 *          in the called API. It shall be returned only when no other return 
 *          status is applicable.
 */
#define COREDIAG_API_STATUS_NOT_OK                            ( 0x00000001 )

/*! \brief This is a generic return status to indicate one or more parameters
 *          passed to the API is invalid.
 *          For ex: a pointer is NULL; value passed is outside the enumeration
 *          boundary, values that is passed is outside the boundary as suggested
 *          by the API.
 */
#define COREDIAG_API_STATUS_INVALID_PARAMETER                 ( 0x00000002 )

/*! \brief This return status shall be returned if the handle that is passed
 *          is invalid. For ex: if a disable API is called with a handle which
 *          was not used to enable, this return status shall be returned.
 *          By default, a #COREDIAG_API_HANDLE_INVALID_HANDLE is treated as
 *          invalid value.
 */
#define COREDIAG_API_STATUS_INVALID_HANDLE                    ( 0x00000003 )

/*! \brief This return status can be returned by any API if the API is called
 *          before the COREDIAG has been initialised. The initialisation shall be
 *          done only once from within MH Core MW. The individual component need
 *          not initialise the COREDIAG.
 */
#define COREDIAG_API_STATUS_COREDIAG_NOT_INITIALISED          ( 0x00000004 )

/*! \brief This return status shall be given the API if one or more parameter 
 *          types that are passed as part of the API are not available in the 
 *          list that is maintained by COREDIAG.
 */
#define COREDIAG_API_STATUS_PARAM_NOT_AVAILABLE               ( 0x00000005 )

/*! \brief This return status shall be given if the number of intances is not
 *          found for the given parameter type.
 */
#define COREDIAG_API_STATUS_NUM_INSTANCES_NOT_FOUND           ( 0x00000006 )

/*! \brief This status shall be returned by the API if another request with the 
 *          same handle already exists. This is applicable if there is a request
 *          in asynchronous mode already in Queue.
 */
#define COREDIAG_API_STATUS_REQUEST_HANDLE_ALREADY_EXISTS     ( 0x00000007 )

#define COREDIAG_API_STATUS_NOT_SUPPORTED                     ( 0x00000008 )

#define COREDIAG_API_STATUS_HANDLE_FOUND                      ( 0x00000009 )

#define COREDIAG_API_STATUS_MAX_PARAMETERS_REACHED            ( 0x00000010 )
/********************     CLIENT RELATED RETURN STATUS     ********************/


/*! \brief This status shall be returned by #COREDIAG_API_CLIENT_Register.
 *          When this API is called, COREDIAG internally tries to call all the 
 *          initialise callback functions & tries to register its own callbacks.
 *          If all of them are ok, this status will be returned.
 */
#define COREDIAG_API_STATUS_CLIENT_REGISTER_SUCCESS           ( 0x00000100 )

/*! \brief This status shall be returned by #COREDIAG_API_CLIENT_Register.
 *          When this API is called, COREDIAG internally tries to call all the 
 *          initialise callback functions & tries to register its own callbacks.
 *          If one or more of callbacks results in failure, the below status
 *          shall be returned.
 */
#define COREDIAG_API_STATUS_CLIENT_REGISTER_FAILED            ( 0x00000101 )

/*! \brief This status shall be returned by #COREDIAG_API_CLIENT_Register.
 *          This status shall be returned if maximum number of clients has 
 *          already reached. The maximum number is defined internal to COREDIAG.
 */
#define COREDIAG_API_STATUS_CLIENT_MAX_CLIENTS_REACHED        ( 0x00000102 )

#define COREDIAG_API_STATUS_UNREGISTRATION_FAILED             ( 0x00000103 )


/*****************     PARAM MONITOR RELATED RETURN STATUS     ****************/



/*! \brief This status shall be returned by Param monitoring APIs. This status
 *         indicates the registration of the specified is successful. The APIs
 *         #COREDIAG_API_PARAM_Value_Change_Notification_Enable &
 *         #COREDIAG_API_PARAM_DriverThreshold_Enable shall return this status.
 */
#define COREDIAG_API_STATUS_PARAM_MONITOR_REGISTER_SUCCESS    ( 0x00000200 )

/*! \brief This status shall be returned if registration fails for some reason.
 *         The APIs #COREDIAG_API_PARAM_Value_Change_Notification_Enable &
 *         #COREDIAG_API_PARAM_DriverThreshold_Enable shall return this status.
 */
#define COREDIAG_API_STATUS_PARAM_MONITOR_REGISTER_FAILED     ( 0x00000201 )

/*! \brief This status shall be returned if Panorama Agent requests to monitor
 *         a parameter which is not registered by any component with COREDIAG.
 *         The APIs #COREDIAG_API_PARAM_Value_Change_Notification_Enable &
 *         #COREDIAG_API_PARAM_DriverThreshold_Enable shall return this status.
 */
#define COREDIAG_API_STATUS_PARAM_MONITOR_PARAM_NOT_AVAILABLE ( 0x00000202 )

/*! \brief This status shall be returned if we already have the maximum number
 *         of param monitor requests that is supported by COREDIAG.
 *         The APIs #COREDIAG_API_PARAM_Value_Change_Notification_Enable &
 *         #COREDIAG_API_PARAM_DriverThreshold_Enable shall return this status.
 */
#define COREDIAG_API_STATUS_PARAM_MONITOR_MAX_PARAMS_REACHED  ( 0x00000203 )



/*****************     GET PARAM RELATED RETURN STATUS     ****************/



/*! \brief This is a reutrn status to indicate the Get Param request made by 
 *         Panorama Agent is successful. This shall be returned only in case of
 *         synchronous response scenario i.e., the component responsible for the
 *         parameter returns the value within the context of the API.
 *         #COREDIAG_API_PARAM_GetParam_Value returns this status.
 */
#define COREDIAG_API_STATUS_GET_PARAM_SUCCESS                 ( 0x00000300 )

/*! \brief This return status indicates that the specified parameter requested
 *         by the Panorama Agent is not registered by any component. In regular
 *         product scneario, This error must be rarely seen. Possibilities to get
 *         this error. \n
 *         1. There is a mismatch between the Panorama Agent & the component 
 *            configuration. \n
 *         2. Panorama Agent requests for data immediately on boot-up; before 
 *            the component has registered. \n
 *         3. The component is not present in the current project. \n
 *         #COREDIAG_API_PARAM_GetParam_Value returns this status.
 */
#define COREDIAG_API_STATUS_GET_PARAM_PARAM_NOT_AVAILABLE     ( 0x00000301 )

/*! \brief This return status indicates that the component could not provide the 
 *         value for the specified param. Possible reasons: \n
 *         1. The Parameter may not be in active(running) mode. \n
 *         2. The device may not be available at the instance request is made. \n
 *         #COREDIAG_API_PARAM_GetParam_Value returns this status.
 */
#define COREDIAG_API_STATUS_GET_PARAM_VALUE_NOT_AVAILABLE     ( 0x00000302 )

/*! \brief This return status indicates something went wrong in processing the
 *         request. This error can be internal to COREDIAG or error communicated
 *         from the component responsible for the parameter. \n
 *         Possible Reasons: \n
 *         1. Failure to get a semaphore lock \n
 *         2. Timeout to lock a specific table/data and so on. \n
 *         3. Someone unspecified error. \n
 *         #COREDIAG_API_PARAM_GetParam_Value returns this status.
 */
#define COREDIAG_API_STATUS_GET_PARAM_FAILED                  ( 0x00000303 )

/*! \brief This return status indicates the component responsible for the specified
 *         parameter needs time to process the request & hence the request is 
 *         accepted as asynchronous mode. Once the data is available, the response
 *         callback shall be called.
 *         #COREDIAG_API_PARAM_GetParam_Value returns this status.
 */
#define COREDIAG_API_STATUS_GET_PARAM_IN_PROGRESS             ( 0x00000304 )

/*! \brief This return status indicates maximum number of requests supported for
 *         get param request has been reached. The most possible reason for this
 *         maybe if there are many requests which are processed under asynchronous 
 *         mode. If all the calls are being processed in synchronous mode, this 
 *         error must not be seen.
 *         #COREDIAG_API_PARAM_GetParam_Value returns this status.
 */
#define COREDIAG_API_STATUS_GET_PARAM_MAX_REQUESTS_REACHED    ( 0x00000305 )



/*****************     SET PARAM RELATED RETURN STATUS     ****************/



/*! \brief 
 */
#define COREDIAG_API_STATUS_SET_PARAM_SUCCESS                 ( 0x00000400 )

/*! \brief 
 */
#define COREDIAG_API_STATUS_SET_PARAM_PARAM_NOT_AVAILABLE     ( 0x00000401 )

/*! \brief 
 */
#define COREDIAG_API_STATUS_SET_PARAM_FAILED                  ( 0x00000402 )

/*! \brief 
 */
#define COREDIAG_API_STATUS_SET_PARAM_IN_PROGRESS             ( 0x00000403 )

/*! \brief 
 */
#define COREDIAG_API_STATUS_SET_PARAM_MAX_REQUESTS_REACHED    ( 0x00000404 )



/*****************     ACTION RELATED RETURN STATUS     ****************/



/*! \brief 
 */
#define COREDIAG_API_STATUS_ACTION_SUCCESS                 ( 0x00000500 )

/*! \brief 
 */
#define COREDIAG_API_STATUS_ACTION_PARAM_NOT_AVAILABLE     ( 0x00000501 )

/*! \brief 
 */
#define COREDIAG_API_STATUS_ACTION_FAILED                  ( 0x00000502 )

/*! \brief 
 */
#define COREDIAG_API_STATUS_ACTION_IN_PROGRESS             ( 0x00000503 )

/*! \brief 
 */
#define COREDIAG_API_STATUS_ACTION_MAX_REQUESTS_REACHED    ( 0x00000504 )

#define COREDIAG_API_STATUS_ACTION_NOT_SUPPORTED           ( 0x00000505 )



/******************     LIST CREATE RELATED RETURN STATUS     *****************/



/*! \brief This return status indicates
 */
#define COREDIAG_API_STATUS_LIST_CREATE_SUCCESS               ( 0x00000600 )

/*! \brief 
 */
#define COREDIAG_API_STATUS_LIST_CREATE_PARAM_NOT_SUPPORTED   ( 0x00000601 )

/*! \brief 
 */
#define COREDIAG_API_STATUS_LIST_CREATE_FAILED                ( 0x00000602 )

/*! \brief 
 */
#define COREDIAG_API_STATUS_LIST_CREATE_NOT_SUPPORTED         ( 0x00000603 )



/******************    LIST DESTROY RELATED RETURN STATUS     *****************/



/*! \brief This status shall be returned if the destroy list request is 
 *          successfully serviced by the COREDIAG. This status shall be returned
 *          by #COREDIAG_API_LIST_ParamList_Destroy. 
 */
#define COREDIAG_API_STATUS_LIST_DESTROY_SUCCESS              ( 0x00000700 )

/*! \brief This status shall be returned if the destroy list request fails for
 *          some unknown reason within COREDIAG. This status shall be returned
 *          by #COREDIAG_API_LIST_ParamList_Destroy. 
 */
#define COREDIAG_API_STATUS_LIST_DESTROY_FAILED               ( 0x00000701 )


/*! \brief These enumeration values are used to indicate the type of the
 *         data that is being passed.
 */
typedef enum _COREDIAG_API_ABSTRACT_DATATYPE_
{
    /*! \brief Start of enum;for validation purpose only;client should not use */
    COREDIAG_API_ABSTRACT_DATATYPE_START                    = 0X00,
    
    /*! \brief To indicate that datatype is NULL; or there is no data at all */
    COREDIAG_API_ABSTRACT_DATATYPE_NULL                     = 0X01,
    
    /*! \brief To indicate the data passed is a 32 bit signed integer number */
    COREDIAG_API_ABSTRACT_DATATYPE_32_BITS_INTEGER          = 0X02,
    
    /*! \brief To indicate the data passed is a 32 bit unsigned integer number */
    COREDIAG_API_ABSTRACT_DATATYPE_32_BITS_UNSIGNED_INTEGER = 0X03,
    
    /*! \brief To indicate the data passed is of boolean(true/false) type */
    COREDIAG_API_ABSTRACT_DATATYPE_BOOLEAN                  = 0X04,
    
    /*! \brief To indicate the data passed is of type string-char array */
    COREDIAG_API_ABSTRACT_DATATYPE_STRING                   = 0X05,
    
    /*! \brief To indicate the data passed consists of date & time */
    COREDIAG_API_ABSTRACT_DATATYPE_DATE_TIME                = 0X06,

    /*! \brief To indicate the data passed in invalid */ 
    COREDIAG_API_ABSTRACT_DATATYPE_INVALID                  = 0X08,
    
    /*! \brief End of enum;for validation purpose only;client should not use */
    COREDIAG_API_ABSTRACT_DATATYPE_END                      = 0X09
    
} COREDIAG_API_ABSTRACT_DATATYPE;


/*! \brief These enumeration values are used to indicate the relational operation
 *         w.r.t to the reference value provided. Any change in the new value 
 *         w.r.t to the reference value matching this relational type shall be
 *         notified to Panorama Agent. All other value changes shall be ignored.
 *         For ex: If the relational type provided is #COREDIAG_API_RELATION_EQUAL,
 *         reference value as 50; and parameter is for signal strength. If the 
 *         component responsible for signal returns the value 49 or 51; it will
 *         be ignored. Only if the component returns the value as 50; it will be 
 *         notified to Panorama Agent.
 *         
 */
typedef enum _COREDIAG_API_RELATION_
{
    /*! \brief Start of enum;for validation purpose only;client should not use */
    COREDIAG_API_RELATION_START            = 0x00,

    /*! \brief Indicates incoming value equal to reference value must be notified */
    COREDIAG_API_RELATION_EQUAL            = 0x01,

    /*! \brief Indicates any value not equal to reference must be notified */
    COREDIAG_API_RELATION_NOT_EQUAL        = 0x02,

    /*! \brief Indicates incoming value greater than reference value notified */
    COREDIAG_API_RELATION_GREATER_THAN     = 0x03,

    /*! \brief Indicates incoming value less than reference value to be notified */
    COREDIAG_API_RELATION_LESSER_THAN      = 0x04,

    /*! \brief Indicates incoming value equal to or greater than reference value 
     *         must be notified */
    COREDIAG_API_RELATION_GREATER_OR_EQUAL = 0x05,

    /*! \brief Indicates incoming value equal to or less than reference value 
     *         must be notified */
    COREDIAG_API_RELATION_LESS_OR_EQUAL    = 0x06,
    
    /*! \brief End of enum;for validation purpose only;client should not use */
    COREDIAG_API_RELATION_END              = 0x07
    
} COREDIAG_API_RELATION;

/*! \brief This enumeration type shall be used to indicate the attribute code.
 */
typedef enum _COREDIAG_API_ATTRIBUTE_CODE_
{
    /*! \brief Start of enum;for validation purpose only;client should not use */
    COREDIAG_API_ATTRIBUTE_CODE_START                            = 0X00,

    /*! \brief */
    COREDIAG_API_ATTRIBUTE_CODE_NULL                             = 0X01,

    /*! \brief */
    COREDIAG_API_ATTRIBUTE_CODE_PROVISION_CODE_STRING            = 0X02,

    /*! \brief */
    COREDIAG_API_ATTRIBUTE_CODE_ACTIVE_REMOTE_SERVER_URL_STRING  = 0X03,

    /*! \brief */
    COREDIAG_API_ATTRIBUTE_CODE_DEFAULT_REMOTE_SERVER_URL_STRING = 0X04,
    
    /*! \brief End of enum;for validation purpose only;client should not use */
    COREDIAG_API_ATTRIBUTE_CODE_END                              = 0X05
    
} COREDIAG_API_ATTRIBUTE_CODE;


/*! \brief */
typedef struct _COREDIAG_API_ABSTRACT_DATA_
{
    /*! \brief */
    COREDIAG_API_ABSTRACT_DATATYPE      data_type;

    /*! \brief */
    COREDIAG_API_ABSTRACT_DATA_STORAGE  data; 
    
} COREDIAG_API_ABSTRACT_DATA;

/*! \brief */
typedef struct _COREDIAG_API_ATTRIBUTE_OBJECT_
{
    /*! \brief */
    char *attr_name;

    /*! \brief */
    char *attr_value;
    
} COREDIAG_API_ATTRIBUTE_OBJECT;

typedef COREDIAG_API_ABSTRACT_DATA_STORAGE COREDIAG_API_PARAMETER_VALUE;
typedef COREDIAG_API_ABSTRACT_DATA COREDIAG_API_ATTRIBUTE_VALUE;


/** 
  * \}
   */


#endif /* #ifndef COREDIAG_API_PARAMS_H */


