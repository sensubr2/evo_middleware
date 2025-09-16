/*
  Copyright (c) NDS Limited 2005

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/**
 * @brief 
 *
 *
 */

#ifndef MSM_PARAMS_BAG_H_
#define MSM_PARAMS_BAG_H_

/******************************************************************************/

/** @addtogroup MSM_PARAMS_BAG_DATATYPES
  * The following typedefs and definitions belong to group MSM_PARAMS_BAG
  *  @{
  */

/**
 * @brief Describes the type of open record. 
 */
typedef enum _MSM_PARAMS_BAG_RECORD_OPEN_TYPE
{
    MSM_PARAMS_BAG_RECORD_OPEN_TYPE_UNDEFINED = 0,    /*!< @brief None of the option is set. the default is to open new file. 
						      in case file already exists, it will be deleted. */
    MSM_PARAMS_BAG_RECORD_OPEN_TYPE_NEW,              /*!< @brief Open new file. in case file already exists, it will be deleted. */
    MSM_PARAMS_BAG_RECORD_OPEN_TYPE_APPEND,           /*!< @brief Open existing file for append. */
    MSM_PARAMS_BAG_RECORD_OPEN_TYPE_AFTER_EXCEPTION,  /*!< @brief Open existing file for append after record exception. */
    MSM_PARAMS_BAG_RECORD_OPEN_TYPE_LAST
} MSM_PARAMS_BAG_RECORD_OPEN_TYPE;

/**
 * @brief Describes the type of mediaconn parameters that can be set. 
 */


#define     MSM_PARAMS_BAG_CONN_PARAM_TYPE_NONE                   0x00000000U /*!< @brief None of the parameters in the pbag is set. */
#define     MSM_PARAMS_BAG_CONN_PARAM_TYPE_RECORD_OPEN_TYPE       0x00000001U /*!< @brief The record_open_type parameter is set. */
#define     MSM_PARAMS_BAG_CONN_PARAM_TYPE_LAST                   0x00000002U

typedef uint32_t MSM_PARAMS_BAG_CONN_PARAM_TYPE;


/**
 * @brief Describes the type of mediaconn parameters that can be set. 
 */


#define     MSM_PARAMS_BAG_PROTECTION_TYPE_NONE					0x00000000U /*!< @brief None of the parameters in the pbag is set. */
#define     MSM_PARAMS_BAG_PROTECTION_TYPE_CA					0x00000001U /*!< @brief Content protection type CA. */
#define     MSM_PARAMS_BAG_PROTECTION_TYPE_DRM					0x00000002U /*!< @brief Content protection type DRM. */

typedef uint32_t MSM_PARAMS_BAG_PROTECTION_TYPE;

/**
 * @brief A parameter bag for a specific media-conn. 
 */
typedef struct _MSM_PARAMS_BAG_CONN_PARAMS_BAG 
{
    MSM_PARAMS_BAG_CONN_PARAM_TYPE                       params_bit_mask;  /*!< @brief A bitmap of parameter type as described in MS_DEVICEMAN_CONN_PARAM_TYPE.
						       Specify the parameters that are set in the pbag. */
    MSM_PARAMS_BAG_RECORD_OPEN_TYPE  record_open_type; /*!< @brief The recording connection previous information: new, 
						       appended to the file specified in dest system locator, or 
						       append after record exception */
    MSM_PARAMS_BAG_PROTECTION_TYPE protection_type; /*!< @brief Content protection type (i.e CA/DRM) */
} MSM_PARAMS_BAG_CONN_PARAMS_BAG;

#define MSM_PARAMS_BAG_CONN_PARAMS_NULL_HANDLE (0)

/** @} 
  * End of group belonging
  */


#endif  /* MS_DEVICEMAN_H_ */



