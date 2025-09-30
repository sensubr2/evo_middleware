/*
	nfbookmark.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/libnf.h>



slim_bool
TBookmark_Initialize(TBookmark *self, TProfile *in_prof)
{
	self->fExclusion = slim_true;	/* default = exclusion */
	return TAttrItemPool_Initialize(&self->fItemPool, in_prof, BOOKMARK_ATTRIBUTES);
}

slim_bool
TBookmark_ItemDelete(TBookmark *self, slim_int in_idx)
{
	slim_int flag,len;
	slim_bool ret;
	slim_char *s;
	TString		group,str;
	
	ret = slim_false;
	flag = 0;
	if (TBookmark_ItemAttribute(self, in_idx, BOOKMARK_ATTR_FLAG, &str)){
		flag = slim_ss_atoi(TString_Locate(str), TString_Length(str), &s, &len);
		TString_Unlocate(str);
	}	
	if ((flag & BOOKMARK_FLAG_PROTECT)!=BOOKMARK_FLAG_PROTECT){
		if ((flag & BOOKMARK_FLAG_FOLDER)==BOOKMARK_FLAG_FOLDER){
			/* delete group */
			if(TBookmark_ItemAttribute(self, in_idx, BOOKMARK_ATTR_GROUP, &group)
				&& group != slim_nil){
				ret = slim_true;
				/* delete all group item */
				while (in_idx!=-1){
					ret = (TBookmark_ItemDeleteX(self, in_idx)==slim_true) ? ret : slim_false;
					in_idx++;
					in_idx = TBookmark_Find(self, in_idx, BOOKMARK_ATTR_GROUP, group);
				}
			}
		} else {
			/* delete item */
			ret = TBookmark_ItemDeleteX(self, in_idx);
		}
	}
	return ret;
}

slim_bool
TBookmark_ItemDeleteAll(TBookmark *self)
{
	slim_int nitem,idx;
	slim_bool	ret;

	nitem = TBookmark_Items(self);
	ret = slim_true;
	for (idx=nitem-1; idx>=0; idx--) {
		if(TBookmark_IsProtect(self, idx)==slim_false){
			ret = (TBookmark_ItemDeleteX(self, idx)==slim_true) ? ret : slim_false;
		}
	}
	return ret;
}

slim_int
TBookmark_ItemAdd(TBookmark *self, TURLString in_url, TString in_title, TString in_group)
{
	slim_bool	ret;
	slim_int	idx, gidx,index;
	slim_char	istr[16];
	TString		url, title, group, flag;

	SLIM_ASSERT(in_url);

	/* make string values */
	gidx = -1;
	if (in_group){
		if ((gidx=TBookmark_Find(self, 0, BOOKMARK_ATTR_GROUP, in_group)) == -1)
			return -1;
		group = String_NewTS(in_group);
	} else {
		group = String_NewSS(slim_nil,0);
	}
	url = String_NewSS(TURLString_Lock(in_url), TURLString_Length(in_url));
	TURLString_Unlock(in_url);
	if (in_title)
		title = String_NewTS(in_title);
	else {
		title = String_NewSS(TURLString_Lock(in_url), TURLString_Length(in_url));
		TURLString_Unlock(in_url);
	}
	flag = String_NewSS(istr, slim_format_int(istr, BOOKMARK_FLAG_NORMALITEM));
	idx = -1;
	gidx = -1;
	if (url != slim_nil && title != slim_nil && group != slim_nil && flag != slim_nil ){
		if (!self->fExclusion || TBookmark_Items(self)==0 ||
		    TBookmark_Find(self, 0, BOOKMARK_ATTR_URL, url) == -1 ||
			TBookmark_Find(self, 0, BOOKMARK_ATTR_TITLE, title ) == -1){
			/* make new item */
			idx = TBookmark_ItemNew(self);
			if (idx >= 0 ){
				ret = TBookmark_ItemSetAttribute(self, idx, BOOKMARK_ATTR_URL, url);
				ret = TBookmark_ItemSetAttribute(self, idx, BOOKMARK_ATTR_TITLE, title) ? ret : slim_false;
				ret = TBookmark_ItemSetAttribute(self, idx, BOOKMARK_ATTR_GROUP, group) ? ret : slim_false;
				ret = TBookmark_ItemSetAttribute(self, idx, BOOKMARK_ATTR_FLAG, flag) ? ret : slim_false;
				if (ret == slim_false){
					TBookmark_ItemDeleteX(self, idx);
					idx = -1;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
					gidx = -1;
#endif
				}
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
				else {
#endif
					if (gidx!=-1){
						/* item insert group foler. bubble up move */
						for (index=idx; index>gidx; index--){
							TBookmark_ItemSwap(self, idx, index);
							idx = index;
						}
					}
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
				}
#endif
			}
		}
	}
	if (url)
		TString_Delete(url);
	if (title)
		TString_Delete(title);
	if (group)
		TString_Delete(group);
	if (flag)
		TString_Delete(flag);
	return idx;
}


void
TBookmark_SetProtect(TBookmark *self, slim_int in_idx, slim_bool in_protect)
{
	slim_int flag,len;
	TString str;
	slim_char istr[16], *s;

	if(TBookmark_ItemAttribute(self, in_idx, BOOKMARK_ATTR_FLAG, &str)){
		flag = slim_ss_atoi(TString_Locate(str), TString_Length(str), &s, &len);
		TString_Unlocate(str);
		if(in_protect)
			flag |= BOOKMARK_FLAG_PROTECT;
		else
			flag &= ~BOOKMARK_FLAG_PROTECT;
		str = String_NewSS(istr, slim_format_int(istr, flag));
		if(str){
			TBookmark_ItemSetAttribute(self, in_idx, BOOKMARK_ATTR_FLAG, str);
			TString_Delete(str);
		}
	}
}

slim_bool
TBookmark_IsProtectX(TBookmark *self, slim_int in_idx)
{
	slim_int flag,len;
	slim_char *s;
	TString str;
	if (TBookmark_ItemAttribute(self, in_idx, BOOKMARK_ATTR_FLAG, &str)){
		flag = slim_ss_atoi(TString_Locate(str), TString_Length(str), &s, &len);
		TString_Unlocate(str);
		if ((flag & BOOKMARK_FLAG_PROTECT)==BOOKMARK_FLAG_PROTECT)
			return slim_true;
	}
	return slim_false;
}

slim_bool
TBookmark_IsProtect(TBookmark *self, slim_int in_idx)
{
	slim_int flag,len;
	slim_char *s;
	TString str;

	if (TBookmark_ItemAttribute(self, in_idx, BOOKMARK_ATTR_FLAG, &str)){
		flag = slim_ss_atoi(TString_Locate(str), TString_Length(str), &s, &len);
		TString_Unlocate(str);
		if ((flag & BOOKMARK_FLAG_PROTECT)==BOOKMARK_FLAG_PROTECT)
			return slim_true;
		if ((flag & BOOKMARK_FLAG_FOLDER)==BOOKMARK_FLAG_FOLDER) {
			/* check child item protect */
			if (TBookmark_ItemAttribute(self, in_idx, BOOKMARK_ATTR_GROUP, &str)) {
				for (;;) {
					in_idx++;
					if ((in_idx = TBookmark_Find(self, in_idx, BOOKMARK_ATTR_GROUP, str))==-1)
						break;
					if (TBookmark_IsProtect(self, in_idx))
						return slim_true;
				}
			}
		}
	}
	return slim_false;
}

slim_int
TBookmark_AddFolder(TBookmark *self, TString in_group)
{
	slim_int idx;
	slim_char istr[16];
	TString url,flag;
	slim_bool ret;

	if (in_group==slim_nil)
		return -1;
	idx = -1;
	url = String_NewSS(slim_nil,0);
	flag = String_NewSS(istr, slim_format_int(istr, BOOKMARK_FLAG_FOLDER));
	if( url != slim_nil && flag != slim_nil ){
		if(TBookmark_Find(self, 0, BOOKMARK_ATTR_GROUP, in_group) == -1){
			idx = TBookmark_ItemNew(self);
			if (idx >= 0){
				ret = TBookmark_ItemSetAttribute(self, idx, BOOKMARK_ATTR_URL, url);
				ret = TBookmark_ItemSetAttribute(self, idx, BOOKMARK_ATTR_TITLE, in_group) ? ret : slim_false;
				ret = TBookmark_ItemSetAttribute(self, idx, BOOKMARK_ATTR_GROUP, in_group) ? ret : slim_false;
				ret = TBookmark_ItemSetAttribute(self, idx, BOOKMARK_ATTR_FLAG, flag) ? ret : slim_false;
				if (ret == slim_false){
					TBookmark_ItemDelete(self, idx);
					idx = -1;
				}
			}
		}
	}
	if(url)
		TString_Delete(url);
	if(flag)
		TString_Delete(flag);
	return idx;
}

slim_bool
TBookmark_IsFolder(TBookmark *self, slim_int in_idx)
{
	slim_int flag,len;
	slim_char *s;
	TString str;

	if (TBookmark_ItemAttribute(self, in_idx, BOOKMARK_ATTR_FLAG, &str)){
		flag = slim_ss_atoi(TString_Locate(str), TString_Length(str), &s, &len);
		TString_Unlocate(str);
		if ((flag & BOOKMARK_FLAG_FOLDER)==BOOKMARK_FLAG_FOLDER)
			return slim_true;
	}
	return slim_false;
}

