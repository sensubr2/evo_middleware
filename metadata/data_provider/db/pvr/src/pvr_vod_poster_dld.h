#ifndef _PVR_VOD_H_
#define _PVR_VOD_H_

#define VOD_POSTER_URL_SIZE (2048)

bool PVR_VOD_CheckAndRequestPosterDownload(uint8_t *event_payload, uint32_t payload_size, bool *is_request_sent);
SYSTEM_STATUS PVR_VOD_HandlePosterDldComplete(uint8_t *event_payload, uint32_t payload_size);
SYSTEM_STATUS PVR_VOD_HandlePosterData(uint8_t *event_payload, uint32_t payload_size);
void  PVR_VOD_PosterDownloadInit(void);
void  PVR_VOD_HandlePVRModeChangeNotification(uint8_t *event_payload, uint32_t payload_size);
void  PVR_VOD_HandleConnectivityStatusNotification(uint8_t *event_payload, uint32_t payload_size);
#endif
