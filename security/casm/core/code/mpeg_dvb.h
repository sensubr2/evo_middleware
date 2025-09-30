#ifndef NDS_MPEG_DVB_H
#define NDS_MPEG_DVB_H

extern void ActionParsePMT(void *payload);
extern void ActionSetCASystemId(void *payload);
extern void ActionEnableCAT(void *payload);
extern void ActionDisableCAT(void *payload);
extern STATUS ActionDisableEMM(void *payload);
extern void ActionCATStatus(void *payload);
/*CQ1275635-Context based xconnection -Core and CASM changes for PIP-WP2*/
extern int isCurrentServiceScrambled(ULONG *scrambledStreams, TAG connection);
extern void CaN3HandleX_SetCwStatus(void *payload);
extern void HandleECMTimedOut(void *payload);

extern void SubmonHandleCWChanged(void);
extern void HandleTDTAvailablity(void);
extern void SubmonHandleTimerExpired(void);
extern void ActionForceDisableCAT(void *payload);
extern USHORT GetCASystemId(void);

#define NDS_CA_SYSTEM_ID_LOW            (0x900)
#define NDS_CA_SYSTEM_ID_HIGH           (0x9FF)

#ifdef BISS_SUPPORT
#define MAX_BISS_KEY_LEN                (0x06)
void SetBISSSessionStatus(BOOLEAN session_status);
void GetBISSSessionStatus(BOOLEAN *session_status);
#endif /*BISS_SUPPORT*/

GCA_STATUS CaSetControlClearModePermission (CA_CONTROL_CLEAR_MODE_VIEWING state, DVB_EVENT_REF* event_ref, UBYTE no_of_services);
BOOLEAN CaGetControlClearModePermission(void);
GCA_STATUS GetServiceSubscriptionStatus(ULONG ca_service_id,SUBSCRIPTION_STATUS* service_subscription_status);
void SetClearModePermission(CASM_PL_SET_CLEAR_MODE_PERMISSION *pld_clear_mode_status);
void SetTempClearmodeViewingPermission(UBYTE value);

#ifdef OCT_USED
void SetSGWAddrssToVerifier(void);
#endif /* OCT_USED */

GCA_STATUS GetSubscriptionMonitoringStatus(SUBSCRIPTION_STATUS *subs_status);

GCA_STATUS GetServiceBitmapRecords(USHORT *number_of_service_bitmap_blocks,
                                   USHORT *service_bitmap_block_record_length);

#endif  /* NDS_MPEG_DVB_H */

