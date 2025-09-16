/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : Util interfaces prototypes
*  File Name           : ppm_la_param_map.h
*  Author              : Akshay Ravindra
*  Originated          :
*
*  Description         : PPM LPS agent interface
*
******************************************************************************/

#ifndef _PPM_LOCAL_AGENT_PARAM_MAP_H_
#define _PPM_LOCAL_AGENT_PARAM_MAP_H_

/******************************************************************************
*  Function Name : PPM_LA_GetBookmarkParams
******************************************************************************/
/*!
*  \brief         Get Bookmarks update info from PPM request params.
*
*  \param[in]     int_params    - PPM internal structure containing all params
*                                 that are set for current request.
*  \param[out]    bookmark_info - Bookmark info for given content.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_LA_GetBookmarkParams(
                                PPM_INT_PARAMS                   *int_params,
                                PPM_API_BOOKMARK_OPERATION_INFO  *bookmark_info);

#endif /* _PPM_LOCAL_AGENT_PARAM_MAP_H_ */

