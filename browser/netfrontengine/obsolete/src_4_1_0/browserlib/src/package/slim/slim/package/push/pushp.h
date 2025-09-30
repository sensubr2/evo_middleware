/*
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* slim_httpd.c */


/* slim_push.c */

SLIM_API slim_bool TPush_Initialize(TPush *self, slim_opaque in_handler_userdata, WAPReaderNotifyStateProc in_proc);
SLIM_API void TPush_Finalize(TPush *self);
SLIM_API slim_int TPush_AllProgress(TPush *self, slim_int in_max_stay);
#ifdef SLIM_CONFIG_USE_PUSHPEER
SLIM_API slim_bool TPushDaemon_Start(TPushDaemon *self);
SLIM_API void TPushDaemon_Stop(TPushDaemon *self);
#endif
SLIM_API slim_bool TPush_PostSIR(TPush *self, slim_byte *in_data, slim_int in_len);
SLIM_API slim_bool TPush_PostSIRByPDU(TPush *self, slim_byte *in_data, slim_int in_len);

/* slim_push_cmd.c */

SLIM_API slim_int TPushStandard_CommandNum(TPushStandard *self);
SLIM_API slim_bool TPushStandard_CommandGet(TPushStandard *self, TPushCommand *out_cmd);
SLIM_API slim_bool TPushStandard_CommandPost(TPushStandard *self, TPushCommand *in_cmd);
SLIM_API slim_bool TPushStandard_ReplyToCommand(TPushStandard *self, TPushCommand *in_cmd);

/* slim_push_handler.c */

SLIM_API slim_int TPushHandler_PostContent(TPushHandler*self, slim_byte *in_content, slim_int in_len, slim_int in_charset, slim_int in_id, TFixedString in_param);

/* slim_push_httpd.c */


/* slim_push_si.c */


/* slim_push_sl.c */


/* slim_push_std.c */

SLIM_API slim_bool TPushStandard_Initialize(TPushStandard *self, slim_opaque in_userdata);
SLIM_API slim_bool TPushStandard_SetTerminalID(TPushStandard *self, slim_char *in_id);
SLIM_API slim_int TPushStandard_StartListening(TPushStandard *self);
SLIM_API void TPushStandard_SetPort(TPushStandard *self, slim_int in_port);
SLIM_API slim_bool TPushStandard_Restore(TPushStandard *self);
SLIM_API slim_int TPushStandard_LoadData(TPushStandard *self, slim_pix in_pix);
SLIM_API TString TPushStandard_GetItemFilename(TPushStandard *self, slim_pix in_pix);
SLIM_API slim_bool TPushStandard_UpdateIndex(TPushStandard * self);
SLIM_API void TPushStandard_DeleteItem(TPushStandard *self, slim_pix in_pix);
SLIM_API slim_bool TPushStandard_PostSIR(TPushStandard *self, slim_byte *in_data, slim_int in_len);
SLIM_API void TPushStandard_Abort(TPushStandard *self);
SLIM_API void TPushStandard_Finalize(TPushStandard *self);
SLIM_API slim_int TPushStandard_AllProgress(TPushStandard *self, slim_int in_max_stay);
SLIM_API slim_bool TPushStandard_IsValidItem(TPushStandard *self, slim_pix in_pix);
SLIM_API slim_bool TPushStandard_Reload(TPushStandard *self);
SLIM_API TPushStandardItem* TPushStandard_LockItem(TPushStandard *self, slim_pix pix);
SLIM_API void TPushStandard_UnlockItem(TPushStandard *self, slim_pix pix);
SLIM_API slim_int TPushStandard_Length(TPushStandard *self);
SLIM_API slim_bool TPushStandard_IsEmpty(TPushStandard *self);
SLIM_API slim_pix TPushStandard_First(TPushStandard *self);
SLIM_API slim_pix TPushStandard_Last(TPushStandard *self);
SLIM_API slim_pix TPushStandard_Next(TPushStandard *self, slim_pix in_pix);
SLIM_API slim_pix TPushStandard_Prev(TPushStandard *self, slim_pix in_pix);
SLIM_API slim_bool TPushStandardSIItem_HasURL(TPushStandardSIItem * self);
SLIM_API slim_bool TPushStandardSIItem_HasSubject(TPushStandardSIItem * self);
SLIM_API slim_int TPushStandardSIItem_LockURL(TPushStandardSIItem * self, slim_char ** out_s);
SLIM_API void TPushStandardSIItem_UnlockURL(TPushStandardSIItem * self);
SLIM_API slim_int TPushStandardSIItem_LockSubject(TPushStandardSIItem * self, slim_char ** out_s);
SLIM_API void TPushStandardSIItem_UnlockSubject(TPushStandardSIItem * self);
SLIM_API slim_bool PushStandardSIItem_Time(slim_time *in_time, slim_time *out_time);
SLIM_API slim_bool TPushStandard_HasSubject(TPushStandard * self, slim_pix in_pix);
SLIM_API slim_int TPushStandard_LockSubject(TPushStandard * self, slim_pix in_pix, slim_char ** out_s);
SLIM_API void TPushStandard_UnlockSubject(TPushStandard * self, slim_pix in_pix);
SLIM_API slim_int TPushStandardItem_LockFrom(TPushStandardItem * self, slim_char ** out_s);
SLIM_API void TPushStandardItem_UnlockFrom(TPushStandardItem * self);
SLIM_API slim_bool TPushStandardItem_ArrivalTime(TPushStandardItem *self, slim_time *out_time);
SLIM_API slim_bool TPushStandard_AreEqual(TPushStandard * self, slim_pix in_a, slim_pix in_b);
SLIM_API slim_bool TPushStandard_IsExpired(TPushStandard *self, slim_pix in_pix, slim_time *in_current_time);
SLIM_API slim_int TPushStandard_SIAction(TPushStandard * self, slim_pix in_a);
SLIM_API slim_int TPushStandard_AutoDelete(TPushStandard *self);

/* slim_time_iso8601.c */


/* slim_token_hpdhead0.c */


/* slim_token_hpdrqst0.c */


/* slim_token_wapctyp0.c */

