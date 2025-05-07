#ifndef __CAPTRANS_ENCODE_H__
#define __CAPTRANS_ENCODE_H__

#include "captrans_http.h"

typedef CAPTRANS_Handle CAPTRANS_ENCODER_Handle;

typedef SYSTEM_STATUS (*CAPTRANS_ENCODE_SendData_func)(CAPTRANS_Handle handle, const CAPTRANS_UTILS_ChunkList *chunk_list);
typedef SYSTEM_STATUS (*CAPTRANS_ENCODE_New_func)     (CAPTRANS_ENCODER_Handle *encoder);
typedef SYSTEM_STATUS (*CAPTRANS_ENCODE_Delete_func)  (CAPTRANS_ENCODER_Handle encoder);
typedef SYSTEM_STATUS (*CAPTRANS_ENCODE_Init_func)    (CAPTRANS_ENCODER_Handle job_handle,
                                                       CAPTRANS_OUTPUT_Handle output_handle,
                                                       CAPTRANS_Handle senddata_handle,
                                                       CAPTRANS_ENCODE_SendData_func sendDataCB,
                                                       CAPTRANS_INPUT_DATA_TYPE data_type);
#endif /*__CAPTRANS_ENCODE_H__*/

