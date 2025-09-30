/* Internal functions for bilateral authentication */


/* CB to read data coming from AUS */
size_t HTTP_RP_BilatAuth_WriteCbData(char *buffer, size_t size, size_t nitems, void *outstream);

/* CB to read headers coming from AUS */
size_t HTTP_RP_BilatAuth_WriteCbHeader(char *buffer, size_t size, size_t nitems, void *outstream);

/* Bilateral authentication : VGC initialization */
SYSTEM_STATUS HTTP_RP_BilatAuth_VgcInit(HTTP_API_Handle_t * handle,
                                            HTTP_RP_APP_ID_t  * appId,
                                            VGC_RP_HANDLE     * backChanHdl,
                                            uint8_t           * challengeForAus,
                                            uint8_t           * initStage);

/* Bilateral authentication : login request */
SYSTEM_STATUS HTTP_RP_BilatAuth_LoginReq(HTTP_API_Handle_t * handle,
                                               char              * url,
                                               uint8_t           * challengeForAusHeader,
                                               SYSTEMUTIL_DLIST_List_t headerList);

/* Check AUS has not sent a Reject response */
SYSTEM_STATUS HTTP_RP_BilatAuth_CheckAusResponse(SYSTEMUTIL_DLIST_List_t headerList);

/* Bilateral authentication : process response to Login request */
SYSTEM_STATUS HTTP_RP_BilatAuth_ProcessLoginResponse(SYSTEMUTIL_DLIST_List_t headerList,
                                                     uint8_t *responseToAusChallenge,
                                                     VGC_RP_HANDLE backChanHdl);
/* Bilateral authentication : Continue request */
SYSTEM_STATUS HTTP_RP_BilatAuth_ContinueReq(HTTP_API_Handle_t * handle,
                                               char              * url,
                                               uint8_t           * responseToAusChallengeHeader);

/* Bilateral authentication : process response to Continue request */
SYSTEM_STATUS HTTP_RP_BilatAuth_ProcessContinueResponse(SYSTEMUTIL_DLIST_List_t headerList);

