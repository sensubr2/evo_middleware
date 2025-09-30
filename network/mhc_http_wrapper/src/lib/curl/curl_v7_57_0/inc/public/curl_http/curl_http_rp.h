/* Curl functions accessing private curl session */


/* Check if the request is a POST */
CURLcode curl_http_rp_request_is_post(CURL * , uint32_t *);


/* If POSTFIELD has been set, returns its value, otherwise -1 */
CURLcode curl_http_rp_postfield_get(CURL *, char **);


/* Figure out how much data there is to post */
CURLcode curl_http_rp_post_size_get(CURL *, size_t *);


/* If a list of custom headers has been set, returns it, otherwise NULL */
struct curl_slist * curl_http_rp_headerlist_get(CURL *);


/* Removes last node from non empty linked list and returns 0; returns -1 if list is empty */
int curl_slist_remove_last(struct curl_slist *);

/* Return multi handle to which easy handle is associated */
CURLM *curl_http_rp_get_multi(CURL * );
