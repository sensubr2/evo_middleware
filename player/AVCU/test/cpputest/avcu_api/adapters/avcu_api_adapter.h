void CallPrivate_get_next_url_param(char          *p_url,
                                    const char    *var,
                                    const char   **p_val,
                                    uint32_t      *p_val_len);
void CallPrivate_parse_drm_query_strings_from_url(char * url_path, uint32_t url_length);


SYSTEM_STATUS Call_AVCU_CreateFrameInjectionContext(uint32_t handle);

SYSTEM_STATUS Call_AVCU_DestroyFrameInjectionContext();

AVCU_API_ERROR_STATUS CallPrivate_AVCU_API_ABRContentRetrievalErrorNotifyEx(AVCU_API_ERROR_STATUS *error_status);

AVCU_API_ERROR_STATUS CallPrivate_AVCU_API_ABRContentRetrievalInvalidErrorNotifyFuncEx(AVCU_API_ERROR_STATUS *error_status);

AVCU_API_ERROR_STATUS CallPrivate_AVCU_API_ABRContentRetrievalErrorNotifyInvalidSessionHandleEx(AVCU_API_ERROR_STATUS *error_status);

AVCU_API_ERROR_STATUS CallPrivate_AVCU_API_ABRContentRetrievalErrorNotify_invalid_contextEx(AVCU_API_ERROR_STATUS *error_status);

SYSTEM_STATUS CallPrivate_AVCU_API_ABRContentRetrievalErrorNotify(SYSTEM_STATUS error_status);

SYSTEM_STATUS CallPrivate_AVCU_API_ABRContentRetrievalInvalidErrorNotifyFunc(SYSTEM_STATUS error_status);

SYSTEM_STATUS CallPrivate_AVCU_API_ABRContentRetrievalErrorNotifyInvalidSessionHandle(SYSTEM_STATUS error_status);

SYSTEM_STATUS CallPrivate_AVCU_API_ABRContentRetrievalErrorNotify_invalid_context(SYSTEM_STATUS error_status);

SYSTEM_STATUS CallPrivate_AVCU_ABRDownloadEofNotify(uint32_t avcu_session_handle);
