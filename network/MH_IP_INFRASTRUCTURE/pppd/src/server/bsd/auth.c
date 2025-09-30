/*-
 * Copyright (c) 1996 - 2001 Brian Somers <brian@Awfulhak.org>
 *          based on work by Toshiharu OHNO <tony-o@iij.ad.jp>
 *                           Internet Initiative Japan, Inc (IIJ)
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * $FreeBSD: src/usr.sbin/ppp/auth.c,v 1.56 2003/10/29 20:32:19 ru Exp $
 */
#include <sys/param.h>
#include <netinet/in.h>
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#include <sys/socket.h>
#include <sys/un.h>

#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>


#include <bsd_common.h>
#include <hdlc.h>
#include <layer.h>
#include <defs.h>
#include <mbuf.h>
#include <timer.h>
#include <fsm.h>
#include <ip.h>
#include <ipcp.h>
#include <descriptor.h>
#include <lcp.h>
#include <ccp.h>
#include <link.h>
#include <ncp.h>
#include <bundle.h>
#include <async.h>
#include <physical.h>
#include <auth.h>
#include <proto.h>
#include <chap.h>
#include <datalink.h>
#include <ua.h>

FILE *
OpenSecret(const char *file)
{
  FILE *fp;
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
  fp = fopen(file, "r");
  PPPD_LOG_INFO(("opening %s",file));
  if (fp == NULL)
    PPPD_LOG_WARN(("OpenSecret: Can't open %s", file));
  return (fp);
}

void
CloseSecret(FILE *fp)
{
  fclose(fp);
}
const char *
Auth2Nam(u_short auth, u_char type)
{
  static char chap[10];

  switch (auth) {
  case PROTO_PAP:
    return "PAP";
  case PROTO_CHAP:
    snprintf(chap, sizeof chap, "CHAP 0x%02x", type);
    return chap;
  case 0:
    return "none";
  }
  return "unknown";
}

char *
findblank(char *p, int flags)
{
  int instring;

  instring = 0;
  while (*p) {
    if (*p == '\\') {
      if (flags & PARSE_REDUCE) {
        memmove(p, p + 1, strlen(p));
        if (!*p)
          break;
      } else
        p++;
    } else if (*p == '"') {
      memmove(p, p + 1, strlen(p));
      instring = !instring;
      continue;
    } else if (!instring && (issep(*p) ||
                             (*p == '#' && !(flags & PARSE_NOHASH))))
      return p;
    p++;
  }

  return instring ? NULL : p;
}

int
MakeArgs(char *script, char **pvect, int maxargs, int flags)
{
  int nargs;

  nargs = 0;
  while (*script) {
    script += strspn(script, " \t");
    if (*script == '#' && !(flags & PARSE_NOHASH)) {
      *script = '\0';
      break;
    }
    if (*script) {
      if (nargs >= maxargs - 1)
        break;
      *pvect++ = script;
      nargs++;
      script = findblank(script, flags);
      if (script == NULL)
        return -1;
      else if (!(flags & PARSE_NOHASH) && *script == '#')
        *script = '\0';
      else if (*script)
        *script++ = '\0';
    }
  }
  *pvect = NULL;
  return nargs;
}
void
auth_GetDetails(struct bundle *bundle, char *filePath)
{

  PPPD_LOG_FN_ENTRY((__FUNCTION__));

  FILE *fp;
  int n, lineno;
  char *vector[5], buff[LINE_LEN];

/*  fp = OpenSecret(PPPD_PAP_SECRETS_FILE);*/
  fp = OpenSecret(filePath);
  lineno = 0;
  if (fp != NULL) {
    while (fgets(buff, sizeof buff, fp)) {
      lineno++;
      if (buff[0] == '#')
        continue;
      buff[strlen(buff) - 1] = 0;
      memset(vector, '\0', sizeof vector);
      if ((n = MakeArgs(buff, vector, VECSIZE(vector), PARSE_REDUCE)) < 0)
        PPPD_LOG_WARN(( "%s: %d: Invalid line\n", PPPD_PAP_SECRETS_FILE, lineno));
      if (n < 2)
        continue;
      if(strcmp(bundle->cfg.auth.name,vector[0])==0)
      {
	strcpy(bundle->cfg.auth.key,vector[1]);
        CloseSecret(fp);
        return;
      }

    }
    CloseSecret(fp);
  }


}
static void
AuthTimeout(void *vauthp)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
    struct authinfo *authp = (struct authinfo *)vauthp;

    timer_Stop(&authp->authtimer);
    if (--authp->retry > 0)
    {
        authp->id++;
        (*authp->fn.req)(authp);
        timer_Start(&authp->authtimer);
    }
    else
    {
        PPPD_LOG_ERROR(("Auth: No response from server\n"));
        datalink_AuthNotOk(authp->physical->dl);
    }
}

void
auth_Init(struct authinfo *authp, struct physical *p, auth_func req,
          auth_func success, auth_func failure)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
    PPPD_LOG_INFO((" Inside function <%s> \n", __FUNCTION__));

    memset(authp, '\0', sizeof(struct authinfo));
    authp->cfg.fsm.timeout = DEF_FSMRETRY;
    authp->cfg.fsm.maxreq = DEF_FSMAUTHTRIES;
    authp->cfg.fsm.maxtrm = 0;	/* not used */
    authp->fn.req = req;
    authp->fn.success = success;
    authp->fn.failure = failure;
    authp->physical = p;
}

void
auth_StartReq(struct authinfo *authp)
{
	PPPD_LOG_FN_ENTRY((__FUNCTION__));
    timer_Stop(&authp->authtimer);

    PPPD_LOG_INFO(("\n Entering ...  <%s> \n", __FUNCTION__));

    authp->authtimer.func = AuthTimeout;
    authp->authtimer.name = "auth";
    authp->authtimer.load = authp->cfg.fsm.timeout * SECTICKS;
    authp->authtimer.arg = (void *)authp;
    authp->retry = authp->cfg.fsm.maxreq;
    authp->id = 1;
    (*authp->fn.req)(authp);
    timer_Start(&authp->authtimer);
}

void
auth_StopTimer(struct authinfo *authp)
{
    timer_Stop(&authp->authtimer);
}

struct mbuf *
auth_ReadHeader(struct authinfo *authp, struct mbuf *bp)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
  int len;

    len = m_length(bp);
    if (len >= sizeof authp->in.hdr)
    {
        bp = mbuf_Read(bp, (u_char *)&authp->in.hdr, sizeof authp->in.hdr);
        if (len >= ntohs(authp->in.hdr.length))
        return bp;
        authp->in.hdr.length = htons(0);
        PPPD_LOG_WARN(("auth_ReadHeader: Short packet (%d > %d) !\n",
               ntohs(authp->in.hdr.length), len));

    }
    else
    {
        authp->in.hdr.length = htons(0);
        PPPD_LOG_WARN(("auth_ReadHeader: Short packet header (%d > %d) !\n",
               (int)(sizeof authp->in.hdr), len));
    }

    m_freem(bp);
    return NULL;
}

struct mbuf *
auth_ReadName(struct authinfo *authp, struct mbuf *bp, int len)
{
  PPPD_LOG_FN_ENTRY((__FUNCTION__));
    if (len > sizeof authp->in.name - 1)
    {	
    PPPD_LOG_WARN(("auth_ReadName: Name too long (%d) !\n", len));
    }	
    else
    {
        int mlen = m_length(bp);

        if (len > mlen)
	{
        PPPD_LOG_WARN(("auth_ReadName: Short packet (%d > %d) !\n",
                 len, mlen));
	}
        else
        {
            bp = mbuf_Read(bp, (u_char *)authp->in.name, len);
            authp->in.name[len] = '\0';
            return bp;
        }
    }

    *authp->in.name = '\0';
    m_freem(bp);
    return NULL;
}
