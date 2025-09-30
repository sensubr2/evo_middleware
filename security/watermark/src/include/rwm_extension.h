#ifndef H_RWM_EXTENSION
#define H_RWM_EXTENSION

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RWMX_STATUS_OK                          0
#define RWMX_STATUS_FAIL                        1
#define RWMX_STATUS_BUFFER_NOT_READY            2
#define RWMX_STATUS_BUFFER_TOO_SMALL            3

#define RWMX_NOTIFY_NEW_IMAGE_STATUS     0x00000001

#define UNKNOWN_PRESENTATION_SESSION_ID  0xFFFFFFFFU
#define DEFAULT_CLIENT_HANDLE            0xFFFFFFFFU

#define RWMX_ALPHA_TAG	      1
#define RWMX_IMAGE_INDEX_TAG	2  /*This value is changed every time an image is modified*/
#define RWMX_HEIGHT_TAG	      3	/* Image height, in case value is 0 image height is defined in image header itself*/
#define RWMX_WIDTH_TAG	      4	/* Image width, in case value is 0 image width is defined in image header itself*/
#define RWMX_FORMAT_TAG          5 /* Image format: 0 - PNG, 1 - pixels map, 2 - palletized BMP */
#  define RWMX_FORMAT_PNG              0
#  define RWMX_FORMAT_PIXMAP           1
#  define RWMX_FORMAT_PALLETIZED_BMP   2

#define RWMX_PRESENTATION_SESSION_ID_TAG 6 /*presentation session id for which notification is sent*/
#define RWMX_PRESENTATION_STATUS_TAG 7 /*optional: the status of presentation session for which notification is sent*/
#  define RWMX_PRESENTATION_STATUS_RENEW  0
#  define RWMX_PRESENTATION_STATUS_REMOVE 1

typedef enum
{
   RWMX_PREPARE_STAGE,
   RWMX_RUN_STAGE
}RWMX_STAGE_DEF;

typedef uint32_t NOTIFY_RWMX_FUNC_TYPE(uint32_t notification_type, uint32_t client_handle,
                                       uint8_t const *in_params, uint32_t in_params_len,
                                       uint8_t *out_buf, uint32_t *out_buf_len);

uint32_t RWMX_Startup(RWMX_STAGE_DEF stage,
                      uint8_t const *in_params, uint32_t in_params_len,
                      uint8_t *out_params, uint32_t *out_params_len);
uint32_t RWMX_SetNotifyFunction (uint32_t client_handle, NOTIFY_RWMX_FUNC_TYPE *callback);
uint32_t RWMX_GetImageProperties (uint32_t presentation_session_id,
                                  uint8_t *properties_out_buf, uint32_t *properties_out_buf_len);
uint32_t RWMX_GetImage (uint32_t presentation_session_id,
                        uint8_t *image, uint32_t *image_len,
                        uint8_t *properties_out_buf, uint32_t *properties_out_buf_len);
uint32_t RWMX_Request(uint32_t request_type,
                      uint8_t const *in_params, uint32_t in_params_len,
                      uint8_t *out_params, uint32_t *out_params_len);

#define RWMX_REQUEST_AREAS_UPDATE 0

uint32_t RWMX_Setup (uint8_t *data_descriptors, uint32_t data_descriptors_len);

/**************************************************************************************/
/* RWMX_Setup tags:                                                                    */
/**************************************************************************************/

/* Tags allocated for debug purpose: 0x01 - 0x0f (should not be supported in release) */
#define DBG_MAX_ALPHA_TAG              0x01 /*Max alpha. It does not works in first cycle*/
#define DBG_TIME_TO_WAIT_TAG           0x02 /* Time from finishing of one cycle time to start of the next cycle */
#define DBG_FADEIN_IN_MILLIS_TAG       0x03
#define DBG_FADEOUT_IN_MILLIS_TAG      0x04
#define DBG_DURATION_TAG               0x05 /* Duration on Max alpha */
#define DBG_DELAY_TAG                  0x06
#define DBG_FADE_IN_STEP_MILLIS_TAG    0x07
#define DBG_FADE_OUT_STEP_MILLIS_TAG   0x08

#ifdef __cplusplus
}
#endif
#endif
