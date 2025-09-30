/*
	slim_push.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/package/push/libpush.h>

#ifdef SLIM_CONFIG_USE_PUSHPEER
#include <slim/package/push/pushpeer.h>
static void TPush_PushNotifyCallback(TPushDaemon *daemon, slim_int in_type, slim_int in_charset, slim_char *in_buf, slim_int in_len, slim_opaque in_aux);
static slim_int TPushDaemon_Progress(TPushDaemon *self);
#endif

SLIM_API slim_bool
TPush_Initialize(TPush *self, slim_opaque in_handler_userdata, WAPReaderNotifyStateProc in_proc)
{
	if(!THTTPD_Initialize(&self->fHTTPD))
		return slim_false;
	if(!THTTPDEntityHandler_Initialize(&self->fEntityHandler, &self->fPushHandler)){
		THTTPD_Finalize(&self->fHTTPD);
		return slim_false;
	}
	if(!TPushHandler_Initialize(&self->fPushHandler, in_handler_userdata, in_proc)){
		THTTPDEntityHandler_Finalize(&self->fEntityHandler);
		THTTPD_Finalize(&self->fHTTPD);
		return slim_false;
	}
#ifdef SLIM_CONFIG_USE_PUSHPEER
	if(!TPushDaemon_Initialize(&self->fPushDaemon)) {
		TPushHandler_Finalize(&self->fPushHandler);
		THTTPDEntityHandler_Finalize(&self->fEntityHandler);
		THTTPD_Finalize(&self->fHTTPD);
		return slim_false;
	}
	TPushDaemon_SetNotifyProc(&self->fPushDaemon, TPush_PushNotifyCallback, (slim_opaque)self);
#endif
	return slim_true;
}

SLIM_API void
TPush_Finalize(TPush *self)
{
	THTTPDEntityHandler_Finalize(&self->fEntityHandler);
	THTTPD_Finalize(&self->fHTTPD);
	TPushHandler_Finalize(&self->fPushHandler);
#ifdef SLIM_CONFIG_USE_PUSHPEER
	TPushDaemon_Finalize(&self->fPushDaemon);
#endif
}

SLIM_API slim_int
TPush_AllProgress(TPush *self, slim_int in_max_stay)
{
	slim_int min_sleep, sleep, res;

	min_sleep = sleep = SLIM_INT_MAX;

	res = THTTPD_Progress(&self->fHTTPD, &sleep);
	min_sleep = SLIM_MIN(min_sleep, sleep);

	res = TPushHandler_Progress(&self->fPushHandler, &sleep, in_max_stay);
	min_sleep = SLIM_MIN(min_sleep, sleep);

	sleep = THTTPDEntityHandler_Progress(&self->fEntityHandler);
	min_sleep = SLIM_MIN(min_sleep, sleep);

#ifdef SLIM_CONFIG_USE_PUSHPEER
	sleep = TPushDaemon_Progress(&self->fPushDaemon);
	min_sleep = SLIM_MIN(min_sleep, sleep);
#endif

	return min_sleep;
}

#ifdef SLIM_CONFIG_USE_PUSHPEER
static void
TPush_PushNotifyCallback(TPushDaemon *daemon, slim_int in_type, slim_int in_charset, slim_char *in_buf, slim_int in_len, slim_opaque in_aux)
{
	TPush *self = (TPush *)in_aux;
	TPush_PostContent(self, in_buf, in_len, in_charset, in_type, slim_nil);
}
#endif

/* TPushDaemon */

#ifdef SLIM_CONFIG_USE_PUSHPEER

#define SLIM_PUSH_IDLE_WAIT_TIME 3000

static slim_int get_header_ss(slim_char *in_header_buf,
                              slim_int   in_header_len,
                              slim_char *in_type,
                              slim_int  *out_value_ofs,
                              slim_int  *out_value_len);
static slim_int push_content_type_value(slim_char *in_value_buf,
                                        slim_int in_value_len,
                                        slim_int *out_content_type,
                                        slim_int *out_charset);
static slim_int push_content_type_value(slim_char *in_value_buf,
                                        slim_int in_value_len,
                                        slim_int *out_content_type,
                                        slim_int *out_charset);
static slim_int push_type_ss(slim_char *in_type_buf,
                             slim_int in_type_len);
static slim_int push_id_ss(slim_char *in_id_buf,
                           slim_int in_id_len);

SLIM_API slim_bool
TPushDaemon_Start(TPushDaemon *self)
{
	if (self->fDesc == -1) {
		self->fDesc = appPushOpenPeer();
		return self->fDesc != -1;
	} else {
		return slim_true;
	}
}

SLIM_API void
TPushDaemon_Stop(TPushDaemon *self)
{
	if (self->fDesc != -1) {
		appPushClosePeer(self->fDesc);
		self->fDesc = -1;
	}
}

static slim_int
TPushDaemon_Progress(TPushDaemon *self)
{
    slim_handle header = slim_nil;
    slim_handle body = slim_nil;
    slim_char *body_buf = slim_nil;
    slim_char *header_buf = slim_nil;
    slim_int header_len;
    slim_int body_len;
	slim_int desc;
    slim_int status;
    slim_int value_ofs;
    slim_int value_len;
    slim_int type = SLIM_E_WAP_CONTENT_TYPE_UNDETERMINED;
    slim_int charset = SLIM_CHARSET_US_ASCII;
    slim_bool do_retry = slim_false;

	desc = self->fDesc;
	if (desc == -1) {
		return SLIM_INT_MAX;
	}
	
    status = appPushGetDataPeer(desc, slim_false,
                                slim_nil, &header_len,
                                slim_nil, &body_len);
	if (status == SLIM_E_IOSLEEP) return SLIM_INT_MAX;
    if (status == SLIM_E_WOULDBLOCK) return SLIM_PUSH_IDLE_WAIT_TIME;
    if (status != SLIM_E_OK) {
		goto error_exit;
	}

    header = slim_handle_alloc(header_len);
    if (header == slim_nil) {
		goto error_exit_delete;
	}
    
    body = slim_handle_alloc(body_len);
    if (body == slim_nil) {
		goto error_exit_delete;
	}

    header_buf = slim_handle_lock(header);
    body_buf = slim_handle_lock(body);
    
    status = appPushGetDataPeer(desc, slim_true,
                                header_buf, &header_len,
                                body_buf, &body_len);
    if (status != SLIM_E_OK) {
        goto error_exit;
    }

    /* Check the X-Wap-Application-Id header field */
    if (type == SLIM_E_WAP_CONTENT_TYPE_UNDETERMINED) {
        status = get_header_ss(header_buf, header_len,
                               SLIM_T("X-Wap-Application-Id"),
                               &value_ofs, &value_len);
        if (status != SLIM_E_OK) {
            status = get_header_ss(header_buf, header_len,
                                   SLIM_T("Application-Id"),
                                   &value_ofs, &value_len);
        }
        if (status == SLIM_E_OK) {
            type = push_id_ss(header_buf + value_ofs, value_len);
        }
    }

    /* Check the Content-Type header field */
    if (type == SLIM_E_WAP_CONTENT_TYPE_UNDETERMINED) {
        status = get_header_ss(header_buf, header_len,
                               SLIM_TKNAM_HPHDR_Content_Type_,
                               &value_ofs, &value_len);
        if (status == SLIM_E_OK) {
            status = push_content_type_value(header_buf + value_ofs,
                                             value_len,
                                             &type, &charset);
        }
    }

	if (self->fProc) {
		self->fProc(self, type, charset, body_buf, body_len, self->fAux);
	}

    slim_handle_unlock(header);
    slim_handle_unlock(body);
    slim_handle_free(header);
    slim_handle_free(body);

    return 0;

error_exit_delete:
	appPushGetDataPeer(desc, slim_true, slim_nil, &header_len,
					   slim_nil, &body_len);
error_exit:
    if (header_buf != slim_nil) slim_handle_unlock(header);
    if (body_buf != slim_nil) slim_handle_unlock(body);
    if (header != slim_nil) slim_handle_free(header);
    if (body != slim_nil) slim_handle_free(body);

    return SLIM_INT_MAX;
}

static slim_int
get_header_ss(slim_char *in_header_buf,
              slim_int   in_header_len,
              slim_char *in_type,
              slim_int  *out_value_ofs,
              slim_int  *out_value_len)
{
	slim_bool result;
	slim_split_ss ss[3];

    SLIM_SPLIT_SS_SET(ss[0], in_header_buf, in_header_len);
    result = slim_inet_split_header_cs(ss, in_type);
    if(result){
        *out_value_ofs = ss[1].s - in_header_buf;
        *out_value_len = ss[1].len;
        return SLIM_E_OK;
    }
    return SLIM_E_GENERIC;
}

static slim_int
push_content_type_value(slim_char *in_s,
                        slim_int in_len,
                        slim_int *out_content_type,
                        slim_int *out_charset)
{
    /* This code if copied from slim_inet_read_content_type() and
       modified for push */

	slim_char *t;
	slim_int tlen;
	slim_split_ss ss[3];
	slim_bool semicolon;
	TCharSetInfo *charset_info;

	if (in_len == 0)
		return slim_false;
	t = in_s; tlen = in_len;
	slim_ss_zapwhite(&t, &tlen);
	SLIM_SPLIT_SS_SET(ss[0], t, tlen);
	semicolon = slim_splboth_char(ss, ';');
	slim_ss_zapwhite(&ss[1].s, &ss[1].len);
	if(out_content_type)
		*out_content_type = push_type_ss(ss[1].s, ss[1].len);
	if(!out_charset)
		return slim_true;
	if (semicolon){
		while (slim_spltoken_delim(ss, SLIM_T(";"))){
			if (slim_spltoken_delim(&ss[1], SLIM_T(" ="))){
				if (slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_SS("charset"))){
					if (slim_spltoken_delim(&ss[1], SLIM_T(" ="))){
						charset_info = CharSetInfo_Find(ss[2].s, ss[2].len);
						if (charset_info){
							if(out_charset)
								*out_charset = charset_info->fBase.fID;
							return slim_true;
						}
					}
				}
			}
		}
	}
	if(out_charset)
		*out_charset = SLIM_CHARSET_UNKNOWN;
	return slim_true;
}

SLIM_PRIVATE SLIM_ROM slim_char * SLIM_ROM cPushTypeSSTable[] = {
    SLIM_T("text/vnd.wap.si"),
    SLIM_T("text/vnd.wap.sl"),
    SLIM_T("application/vnd.wap.sic"),
    SLIM_T("application/vnd.wap.slc"),
	SLIM_T("application/vnd.wap.sia"),
    SLIM_T("application/vnd.wap.mms-message")
};
SLIM_PRIVATE SLIM_ROM slim_int cPushTypeIDTable[] = {
    SLIM_E_WAP_CONTENT_TYPE_SI,
    SLIM_E_WAP_CONTENT_TYPE_SL,
    SLIM_E_WAP_CONTENT_TYPE_SIC,
    SLIM_E_WAP_CONTENT_TYPE_SLC,
	SLIM_E_WAP_CONTENT_TYPE_SIA,
    SLIM_E_WAP_CONTENT_TYPE_MMS_MESSAGE
};
SLIM_PRIVATE SLIM_ROM slim_char * SLIM_ROM cPushIDNumSSTable[] = {
    SLIM_T("2"),
    SLIM_T("4")
};
SLIM_PRIVATE SLIM_ROM slim_char * SLIM_ROM cPushIDTextSSTable[] = {
    SLIM_T("x-wap-application:wml.ua"),
    SLIM_T("x-wap-application:mms.ua")
};
SLIM_PRIVATE SLIM_ROM slim_int cPushIDIDTable[] = {
    SLIM_E_WAP_CONTENT_TYPE_UNDETERMINED,
    SLIM_E_WAP_CONTENT_TYPE_MMS_MESSAGE
};

static slim_int
push_type_ss(slim_char *in_type_buf,
             slim_int in_type_len)
{
    slim_int i;

    for (i = 0; i < sizeof (cPushTypeSSTable) / sizeof (cPushTypeSSTable[0]); i++) {
        if (slim_ss_istreq_cs(in_type_buf, in_type_len,
			(slim_char*)cPushTypeSSTable[i])) {
			return cPushTypeIDTable[i];
        }
    }
    return SLIM_E_WAP_CONTENT_TYPE_UNDETERMINED;
}

static slim_int
push_id_ss(slim_char *in_id_buf,
           slim_int in_id_len)
{
    slim_int i;
    for (i = 0; i < sizeof (cPushIDNumSSTable) / sizeof (cPushIDNumSSTable[0]); i++) {
        if (slim_ss_istreq_cs(in_id_buf, in_id_len,
			(slim_char*)cPushIDNumSSTable[i])) {
			return cPushIDIDTable[i];
        }
    }
    for (i = 0; i < sizeof (cPushIDTextSSTable) / sizeof (cPushIDTextSSTable[0]); i++) {
        if (slim_ss_istreq_cs(in_id_buf, in_id_len,
			(slim_char*)cPushIDTextSSTable[i])) {
			return cPushIDIDTable[i];
        }
    }
    return SLIM_E_WAP_CONTENT_TYPE_UNDETERMINED;
}
#endif

/* SIR */

static slim_int
SIR_WDPDestinationPort(slim_byte *in_wdp_base, slim_int in_len)
{
	slim_int res = 0;
	res = SLIM_PEEK_16_BE_UA(&in_wdp_base[3]);
	return res;
}

static slim_int
SIR_WDPHeaderLen(slim_byte *in_wdp_base, slim_int in_len)
{
	return (slim_int)in_wdp_base[0];
}

static slim_int
SIR_WDPHeaderSize(slim_byte *in_wdp_base, slim_int in_len)
{
	return SIR_WDPHeaderLen(in_wdp_base, in_len)+1;
}

static slim_int
SIR_WSPHeadersLen(slim_byte *in_wsp_base, slim_int in_len)
{
	return (slim_int)in_wsp_base[2];
}

static slim_int
SIR_WSPHeaderSize(slim_byte *in_wsp_base, slim_int in_len)
{
	return (SIR_WSPHeadersLen(in_wsp_base, in_len)-1) + 4;
}

static slim_int
SIR_WSPApplicationID(slim_byte *in_wsp_base, slim_int in_len)
{
	return (slim_int)in_wsp_base[26];
}

static slim_int
SIR_WSPContentLen(slim_byte *in_wsp_base, slim_int in_len)
{
	return (slim_int)(0x80 ^ in_wsp_base[28]);
}

static slim_int
SIR_ContactPointsLen(slim_byte *in_sir_base, slim_int in_len)
{
	return (slim_int)in_sir_base[4];
}

/* only support one point and IPv4 */
static slim_bool
SIR_ContactPoints(slim_byte *in_sir_base, slim_int in_len, slim_ip_addr *out_addr, slim_int *out_port)
{
	slim_int i, val, len, res_len;
	slim_char *res;
	slim_byte *field_base, *p;

	out_addr->fType = SLIM_IP_ADDR_TYPE_V4;

	len = SIR_ContactPointsLen(in_sir_base, in_len);

	field_base = in_sir_base + 5;
	p = field_base + 1;
	len -= 6;

	*out_port = SLIM_PEEK_16_BE_UA(p);

	p += 2;
	len -= 2;
	val = 0;
	for(i=0; i < 4; i++){
		val = slim_ss_atoi((slim_char*)p, len, &res, &res_len);
		if(len == res_len)
			return slim_false;
		if(val > 256)
			return slim_false;
		out_addr->fAddr[i] = (slim_byte)val;
		if(i != 3 && res[0] != SLIM_C('.'))
			return slim_false;
		res++;
		p = (slim_byte*)res;
	}
	return slim_true;
}

SLIM_API slim_bool
TPush_PostSIR(TPush *self, slim_byte *in_data, slim_int in_len)
{
	slim_int port;
	slim_ip_addr addr;

	SLIM_DP(("sir contact points len %x", SIR_ContactPointsLen(in_data, in_len)));
	if(!SIR_ContactPoints(in_data, in_len, &addr, &port)){
		SLIM_DP(("error"));
		return slim_false;
	}
	SLIM_DP(("port=%d, addr=%d %d %d %d", port, addr.fAddr[0], addr.fAddr[1], addr.fAddr[2], addr.fAddr[3]));

	return TPush_StartTOTCP(self, SLIM_IP_ADDR_TYPE_V4, &addr, port);
}

SLIM_API slim_bool
TPush_PostSIRByPDU(TPush *self, slim_byte *in_data, slim_int in_len)
{
	slim_byte *p;
	slim_int len;
	slim_int header_size;

	p = in_data;
	len = in_len;

	SLIM_DP(("dest port %x", SIR_WDPDestinationPort(p, len)));
	SLIM_DP(("wdp header len %x", SIR_WDPHeaderLen(p, len)));
	header_size= SIR_WDPHeaderSize(p, len);
	p += header_size;
	len -= header_size;
	if(len <= 0)
		return slim_false;
	SLIM_DP(("wsp header len %x", SIR_WSPHeadersLen(p, len)));
	SLIM_DP(("wsp application ID %x", SIR_WSPApplicationID(p, len)));
	SLIM_DP(("wsp content len %x", SIR_WSPContentLen(p, len)));
	if(SIR_WSPApplicationID(p, len) != 0x81)
		return slim_false;

	header_size = SIR_WSPHeaderSize(p, len);
	p += header_size;
	len -= header_size;
	if(len <= 0)
		return slim_false;

	return TPush_PostSIR(self, p, len);
}



#if 0
static SLIM_CONST slim_byte SIR_Data[] = {
0x06, 0x05, 0x04, 0x0b, 0x84, 0x23, 0xf1, /* WDP */ 
0x02, 0x06, 0x1a, 0xb4, 0x96, 0x55, 0x54, 0x5f, 0x50, 0x50, 0x47, 0x5f, 0x53, 0x45, 0x52, 0x56,
    0x45, 0x52, 0x00, 0x92, 0x04, 0x3d, 0x3e, 0xb1, 0x8f, 0xaf, 0x81, 0x8d, 0x98,  /* WSP */
0x01, 0x01, 0x82, 0x00, 0x10, 0x4d, 0x23, 0xf1, 0x31, 0x37, 0x32, 0x2e, 0x31, 0x38, 0x2e,
    0x38, 0x37, 0x2e, 0x31, 0x33, 0x32, 0x01, 0x00, 0x00 /* SIR */
};
static void
test5()
{
	slim_int len, header_size;
	slim_int port;
	slim_ip_addr addr;
	slim_byte *p;
	p = (slim_byte*)SIR_Data;
	len = sizeof(SIR_Data);

	SLIM_DP(("dest port %x", SIR_WDPDestinationPort(p, len)));
	SLIM_DP(("wdp header len %x", SIR_WDPHeaderLen(p, len)));
	header_size= SIR_WDPHeaderSize(p, len);
	p += header_size;
	len -= header_size;
	SLIM_DP(("wsp header len %x", SIR_WSPHeadersLen(p, len)));
	SLIM_DP(("wsp application ID %x", SIR_WSPApplicationID(p, len)));
	SLIM_DP(("wsp content len %x", SIR_WSPContentLen(p, len)));

	header_size = SIR_WSPHeaderSize(p, len);
	p += header_size;
	len -= header_size;
	SLIM_DP(("sir contact points len %x", SIR_ContactPointsLen(p, len)));
	if(!SIR_ContactPoints(p, len, &addr, &port)){
		SLIM_DP(("error"));
		return ;
	}
	SLIM_DP(("port=%d, addr=%d %d %d %d", port, addr.fAddr[0], addr.fAddr[1], addr.fAddr[2], addr.fAddr[3]));
	
}

#endif

