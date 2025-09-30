/*
	nf_meta_util.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/nf/metapack/metapack.h>

SLIM_API slim_bool
slim_meta_parse_time(slim_char *in_str, slim_int in_len, slim_time *out_time)
{
	return slim_time_parse(in_str, in_len, SLIM_TIME_YEAR_CORRECT_DYNAMIC, out_time);
}

SLIM_API slim_int
slim_meta_format_entityescaped_string(slim_char *in_buf, slim_char *in_str, slim_int in_len, slim_int in_charset)
{
	slim_split_ss ss[2];
	slim_char *s = in_buf;
	slim_int len = 0;

	SLIM_SPLIT_SS_SET(ss[0], in_str, in_len);
	while (ss[0].len > 0) {
		slim_i18n_splbefore_delim(&ss[0], in_charset, SLIM_T("<>&\"\'"), 5, in_charset);
		if (ss[1].len > 0) {
			if (s) {
				slim_memcpy(s, ss[1].s, ss[1].len);
				s += ss[1].len;
			}
			len += ss[1].len;
		}
		if (ss[0].len > 0) {
			slim_i18n_splafter_delim(&ss[0], in_charset, SLIM_T("<>&\"\'"), 5, in_charset);
			if (ss[1].len > 0) {
				SLIM_ASSERT(ss[1].len == 1);
				switch (*(ss[1].s)) {
				case '<':
					if (s) {
						slim_memcpy(s, SLIM_T("&lt;"), 4);
						s += 4;
					}
					len += 4;
					break;
				case '>':
					if (s) {
						slim_memcpy(s, SLIM_T("&gt;"), 4);
						s += 4;
					}
					len += 4;
					break;
				case '&':
					if (s) {
						slim_memcpy(s, SLIM_T("&amp;"), 5);
						s += 5;
					}
					len += 5;
					break;
				case '\"':
					if (s) {
						slim_memcpy(s, SLIM_T("&quot;"), 6);
						s += 6;
					}
					len += 6;						
					break;
				case '\'':
					if (s) {
						slim_memcpy(s, SLIM_T("&apos;"), 6);
						s += 6;
					}
					len += 6;						
					break;
				default:
					SLIM_ASSERT(slim_false);
					break;
				}
			}
		}
	}
	return len;
}

#ifdef SLIM_CONFIG_USE_FEED
SLIM_API void
TPanePrefAdjuster_Feed_Init(TPanePrefAdjuster *self)
{
	self->fAdjustPagePrefProc = TBrowserPane_AdjustFeedPagePref;
	self->fAdjustRequestPagePrefProc = slim_nil;
}

SLIM_API slim_bool
TBrowser_WindowReadFeedContent(TBrowser *self, TBrowserWindow *in_window,
							   TUserContent in_content, TPanePrefAdjuster *in_adjuster)
{
	if (!TBrowser_WindowReadUserContent(self, in_window, in_content))
		return slim_false;
	in_window->fRootPane->fNextPanePrefAdjuster = in_adjuster;
	return slim_true;
}

SLIM_API slim_bool
TBrowser_ShowFeedViewerWindow(TBrowser *self, TViewerWindow *in_window,
							  TViewerContent in_content, TPanePrefAdjuster *in_adjuster)
{
	if (!TBrowser_ShowViewerWindow(self, in_window, in_content))
		return slim_false;
	in_window->fBase.fRootPane->fNextPanePrefAdjuster = in_adjuster;
	return slim_true;
}
#endif
