#ifndef __ENC_HEADER_FILE__
#define __ENC_HEADER_FILE__

void ENC_GetStoragePathOfChannelLogoDB(char* file_path);

void MDM_ENC_API_Init(void);

void MDM_ENC_API_Initiate_HouseKeeping(void);

#ifdef ENABLE_ENC_POSTER_FILTERING_SUPPORT
API_MDM_STATUS MDM_ENC_GetPosterStoragePath(API_MDM_POSTER_INFO *poster_info, uint8_t *storage_path);
#endif

/* Method to check whether service logo toc feature enabled or not */
bool MDM_ENC_API_ServiceLogoTocSupported(void);

/* Update service_logo_toc db based on Service db. Update latest LCN/Triplet changes if any */
void MDM_ENC_API_ServiceLogoTocUpdateServiceInfo(char *service_db);

/* Update service_logo_toc db based on Service_Logo db. Update latest MHC logos if any */
void MDM_ENC_API_ServiceLogoTocUpdateUrl(char *service_logo, char *service_db);

/* Reset the service logo TOC entries on notification received */
void MDM_ENC_API_NotifyResetInfo(void);

/* Get poster diagnostics info */
void MDM_ENC_API_GetDiagnosticsPosterAcquitionInfo(char *diaginfo_buffer, uint16_t buffer_size);
#endif
