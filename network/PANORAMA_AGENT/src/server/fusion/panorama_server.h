#ifndef PANORAMA_SERVER_H_
#define PANORAMA_SERVER_H_
#include "panorama_common.h"

#define PANORAMA_SERVER_VERSION (1U)

/*===========================================================================*/
/**  @brief Initialize the IPC server.
  *
  *  @retval	#PANORAMA_MWF_STATUS_OK If successful 
  *  @retval	#other in case of error.
  */
/*===========================================================================*/
SYSTEM_STATUS PANORAMA_SERVER_Init(void);

/*===========================================================================*/
/**  @brief Terminate the IPC server.
  *
  *  @retval	#PANORAMA_MWF_STATUS_OK If successful 
  *  @retval	#other in case of error.
  */
/*===========================================================================*/
SYSTEM_STATUS PANORAMA_SERVER_Term(void);

char * PANORAMA_SERVER_GetEPGVersion(void);
#endif /* PANORAMA_SERVER_H_ */ 
