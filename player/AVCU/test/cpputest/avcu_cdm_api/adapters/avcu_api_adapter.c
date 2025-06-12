#include "avcu_api.c"

void CallPrivate_get_next_url_param(char          *p_url,
                                    const char    *var,
                                    const char   **p_val,
                                    uint32_t      *p_val_len)
{
    get_next_url_param(p_url, var, p_val, p_val_len);
}


void CallPrivate_parse_drm_query_strings_from_url(char * url_path, uint32_t url_length)
{
    parse_drm_query_strings_from_url(url_path, url_length);
}
