#ifndef _SDLM_MSG_H_
#define _SDLM_MSG_H_

#include "sdlm.h"

#ifdef __cplusplus
extern "C" {
#endif

sdlm_stat_t sdlm_msg_init (void);
sdlm_stat_t sdlm_msg_term ();

sdlm_stat_t sdlm_msg_parse_json_msg (const char *json_buf, vscvt_t *vscvt);
sdlm_stat_t sdlm_msg_parse_xmpp_msg (const char *json_buf, const char* xml_buf, vscvt_t *vscvt, const char* recv_src, const char* recv_dst);

sdlm_stat_t sdlm_msg_snd_rbt_notf (msg_callbacks_t *notifyMsg_cb);
sdlm_stat_t sdlm_msg_snd_internal_event_notf(msg_callbacks_t *notifyMsg_cb, const char *event_type);
sdlm_stat_t sdlm_msg_snd_internal_event_notf_with_value(msg_callbacks_t *notifyMsg_cb, const char *event_type, char * value);

#ifdef __cplusplus
}
#endif


#endif
