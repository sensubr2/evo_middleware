/*
	bondi_prompt_cache.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  bondi_prompt_cache.c
 */

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
#include <slim/private/widget/bondisecuritymgr/bondisecuritymgr.h>
#include <slim/private/widget/bondisecuritymgr/bondi_policyparser.h>

#define BONDI_PROMPTCACHE_DATA_BLOCKSIZE (8)


/* Data Structure of 1 entry
   [rule pix(27bits) | storage (1bit) | prompt result (4bits)] <- 1 entry 32 bits
*/
#define BONDI_PROMPTCACHE_DATA_MASK_RULEPIX (0xFFFFFFE0)
#define BONDI_PROMPTCACHE_DATA_MASK_RULEPIX_OFFSET (5)
#define BONDI_PROMPTCACHE_DATA_RULEPIX(val) (((val) & BONDI_PROMPTCACHE_DATA_MASK_RULEPIX) >> BONDI_PROMPTCACHE_DATA_MASK_RULEPIX_OFFSET)
#define BONDI_PROMPTCACHE_DATA_MASK_STORAGE (0x00000010)
#define BONDI_PROMPTCACHE_DATA_MASK_STORAGE_OFFSET (4)
#define BONDI_PROMPTCACHE_DATA_STORAGE(val) (((val) & BONDI_PROMPTCACHE_DATA_MASK_STORAGE) >> BONDI_PROMPTCACHE_DATA_MASK_STORAGE_OFFSET)
#define BONDI_PROMPTCACHE_DATA_MASK_VALUE (0x0000000F)
#define BONDI_PROMPTCACHE_DATA_MASK_VALUE_OFFSET (0)
#define BONDI_PROMPTCACHE_DATA_VALUE(val) (((val) & BONDI_PROMPTCACHE_DATA_MASK_VALUE) >> BONDI_PROMPTCACHE_DATA_MASK_VALUE_OFFSET)

void
TBONDIPromptStorageCookie_Initialize(TBONDIPromptStorageCookie *self, slim_int in_type)
{
	self->fType = in_type;
	self->fState = SLIM_BONDI_PROMPTSTORAGE_COOKIE_STATE_NONE;
	self->fRemain = 0;
	self->fSize = 0;
	self->fReadSize = 0;
	self->fLoadBuf = 0;
}

void
TBONDIPromptStorageCookie_Finalize(TBONDIPromptStorageCookie *self)
{
}

static slim_int
TBONDIPromptCache_CheckPromptDataSize(TBONDIPromptCache *self)
{
	slim_bool ok;
	slim_word *data;

	/* Memory is allocated every BONDI_PROMPTCACHE_DATA_BLOCKSIZE times
	   because of allocation overhead */
	if (self->fAllocatedCount > self->fUsedCount) {
		return SLIM_E_OK;
	}

	if (self->fPromptData == slim_nil) {
		/* first time */
		SLIM_ASSERT(self->fAllocatedCount == 0);
		SLIM_ASSERT(self->fUsedCount == 0);

		/* Memory is allocated once every BONDI_PROMPTCACHE_DATA_BLOCKSIZE size because of allocation overhead. */
		self->fPromptData = slim_vhandle_zeroalloc(sizeof(slim_word) * BONDI_PROMPTCACHE_DATA_BLOCKSIZE);
		if (self->fPromptData == slim_nil) {
			return SLIM_E_NOMEM;
		}
		self->fAllocatedCount = BONDI_PROMPTCACHE_DATA_BLOCKSIZE;
		return SLIM_E_OK; 
	}

	SLIM_ASSERT(self->fAllocatedCount != 0);
	SLIM_ASSERT(self->fUsedCount != 0);

	ok = slim_vhandle_realloc(self->fPromptData, sizeof(slim_word) * (self->fAllocatedCount + BONDI_PROMPTCACHE_DATA_BLOCKSIZE));
	if (!ok) {
		return SLIM_E_NOMEM;
	}
	data = slim_vhandle_lock(self->fPromptData);
	data += self->fAllocatedCount;
	slim_memset(data, 0, sizeof(slim_word) * BONDI_PROMPTCACHE_DATA_BLOCKSIZE);
	slim_vhandle_unlock(self->fPromptData);
	self->fAllocatedCount += BONDI_PROMPTCACHE_DATA_BLOCKSIZE;
	return SLIM_E_OK;
}

slim_int
TBONDIPromptCache_SetPromptResult(TBONDIPromptCache *self, slim_pix in_rule_pix, slim_int in_result,
								  slim_bool in_storage_needed)
{
	slim_int result, storage_bit, size;
	slim_word *data;

	SLIM_ASSERT(in_rule_pix != slim_nil);

	if (in_storage_needed) {
		size = TBONDIPromptCache_SerializedStorageSize(self);
		if (size + BONDI_PREF_PROMPTSTORAGE_ENTRY_DATA_SIZE > SLIM_CONFIG_BONDI_PREF_SIZE) {
			SLIM_DP(("[TBONDIPromptCache] ERROR: Total Prompt Storage Size is over. Total Size=[%d]", size + BONDI_PREF_PROMPTSTORAGE_ENTRY_DATA_SIZE));
			return SLIM_E_OK;
		}
	}

	if (TBONDIPromptCache_FindPromptResult(self, in_rule_pix, slim_nil) != SLIM_E_NOTFOUND) {
		/* duplication */
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	result = TBONDIPromptCache_CheckPromptDataSize(self);
	if (result != SLIM_E_OK) {
		SLIM_ASSERT(result == SLIM_E_NOMEM);
		self->fSerializedRuleNums = 0;
		if (self->fPromptData) {
			slim_vhandle_free(self->fPromptData);
			self->fPromptData = slim_nil;
		}
		return result;
	}

	if (in_storage_needed) {
		storage_bit = 1;
		self->fSerializedRuleNums++;
		self->fStorageDirty = slim_true;
	} else {
		storage_bit = 0;
	}

	data = slim_vhandle_locate(self->fPromptData);
	data += self->fUsedCount;
	*data = (((slim_int)in_rule_pix << BONDI_PROMPTCACHE_DATA_MASK_RULEPIX_OFFSET) & BONDI_PROMPTCACHE_DATA_MASK_RULEPIX) |
			((storage_bit << BONDI_PROMPTCACHE_DATA_MASK_STORAGE_OFFSET) & BONDI_PROMPTCACHE_DATA_MASK_STORAGE) |
		    ((in_result << BONDI_PROMPTCACHE_DATA_MASK_VALUE_OFFSET) & BONDI_PROMPTCACHE_DATA_MASK_VALUE);
	slim_vhandle_unlocate(self->fPromptData);
	self->fUsedCount++;

	return SLIM_E_OK;
}

slim_int
TBONDIPromptCache_FindPromptResult(TBONDIPromptCache *self, slim_pix in_rule_pix, slim_int *out_result)
{
	slim_int i, rule_pix;
	slim_word *d, data;

	SLIM_ASSERT(in_rule_pix != slim_nil);

	if (self->fPromptData == slim_nil) {
		return SLIM_E_NOTFOUND;
	}

	data = 0;
	rule_pix = (((slim_int)in_rule_pix) << BONDI_PROMPTCACHE_DATA_MASK_RULEPIX_OFFSET) & BONDI_PROMPTCACHE_DATA_MASK_RULEPIX;
	d = slim_vhandle_locate(self->fPromptData);
	for (i = 0; i < self->fUsedCount; i++) {
		if ((*d & BONDI_PROMPTCACHE_DATA_MASK_RULEPIX) == (slim_int)rule_pix) {
			data = *d;
			break;
		}
		d++;
	}
	slim_vhandle_unlocate(self->fPromptData);

	if (data == 0) {
		return SLIM_E_NOTFOUND;
	}

	if (out_result != slim_nil) {
		*out_result = BONDI_PROMPTCACHE_DATA_VALUE(data);
	}
	return SLIM_E_OK;
}

void
TBONDIPromptCache_Initialize(TBONDIPromptCache *self)
{
	self->fStorageDirty = slim_false;
	self->fUsedCount = 0;
	self->fAllocatedCount = 0;
	self->fSerializedRuleNums = 0;
	self->fPromptData = slim_nil;
}

void
TBONDIPromptCache_Finalize(TBONDIPromptCache *self)
{
	if (self->fPromptData != slim_nil) {
		SLIM_ASSERT(self->fAllocatedCount != 0);
		SLIM_ASSERT(self->fUsedCount != 0);
		slim_vhandle_free(self->fPromptData);
	}
}

slim_int
TBONDIPromptCache_PromptCacheInfo(TBONDIPromptCache *self,
								  TBONDISecurityPromptCacheInfo **out_info, slim_int *out_num)
{
	slim_int i;
	slim_word *d;

	if (self->fPromptData == slim_nil) {
		SLIM_ASSERT(self->fUsedCount == 0);
		*out_info = slim_nil;
		*out_num = 0;
		return SLIM_E_OK;
	}

	*out_info = (TBONDISecurityPromptCacheInfo*)slim_memory_alloc(self->fUsedCount *
																sizeof(TBONDISecurityPromptCacheInfo));
	*out_num = 0;
	if (*out_info == slim_nil) {
		return SLIM_E_NOMEM;
	}

	d = slim_vhandle_locate(self->fPromptData);
	for (i = 0; i < self->fUsedCount; i++) {
		SLIM_ASSERT(d != slim_nil);
		(*out_info + i)->fRulePix = BONDI_PROMPTCACHE_DATA_RULEPIX(*d);
		(*out_info + i)->fSettingType = BONDI_PROMPTCACHE_DATA_STORAGE(*d);
		(*out_info + i)->fSelectedRuleResult = BONDI_PROMPTCACHE_DATA_VALUE(*d);
		(*out_num)++;
		d++;
	}
	slim_vhandle_unlocate(self->fPromptData);
	SLIM_ASSERT(*out_num == self->fUsedCount);

	return SLIM_E_OK;
}

void
TBONDIPromptCache_ClearPromptData(TBONDIPromptCache *self)
{
	slim_int count;
	slim_bool dirty;

	count = self->fSerializedRuleNums;
	dirty = self->fStorageDirty;
	TBONDIPromptCache_Finalize(self);
	TBONDIPromptCache_Initialize(self);
	if (count > 0 || dirty == slim_true) {
		self->fStorageDirty = slim_true;
	}
}

static slim_int
TBONDIPromptCache_CopyPromptResultFromBuffer(TBONDIPromptCache *self,
									 slim_int in_rule_nums, slim_byte* in_buf)
{
	slim_int i, result;
	slim_word *data, *input;

	if (in_rule_nums == 0 || in_buf == slim_nil) {
		return SLIM_E_OK;
	}

	input = (slim_word*)in_buf;
	result = TBONDIPromptCache_CheckPromptDataSize(self);
	if (result != SLIM_E_OK) {
		SLIM_ASSERT(result == SLIM_E_NOMEM);
		self->fSerializedRuleNums = 0;
		if (self->fPromptData) {
			slim_vhandle_free(self->fPromptData);
			self->fPromptData = slim_nil;
		}
		return result;
	}

	for (i = 0; i < in_rule_nums; i++) {
		result = TBONDIPromptCache_CheckPromptDataSize(self);
		if (result != SLIM_E_OK) {
			SLIM_ASSERT(result == SLIM_E_NOMEM);
			self->fSerializedRuleNums = 0;
			if (self->fPromptData) {
				slim_vhandle_free(self->fPromptData);
				self->fPromptData = slim_nil;
			}
			return result;
		}
		data = slim_vhandle_lock(self->fPromptData);
		slim_memcpy(data + self->fUsedCount++, input + i, sizeof(slim_word));
		slim_vhandle_unlock(self->fPromptData);
		self->fSerializedRuleNums++;
	}

	return SLIM_E_OK;
}

slim_int
TBONDIPromptCache_IsStorageChanged(TBONDIPromptCache *self, slim_bool* out_changed)
{
	*out_changed = self->fStorageDirty;
	return SLIM_E_OK;
}

slim_int
TBONDIPromptCache_SerializedStorageSize(TBONDIPromptCache *self)
{
	if (self->fSerializedRuleNums == 0) {
		return 0;
	} else {
		return BONDI_PREF_PROMPTSTORAGE_ENTRY_DATA_SIZE * self->fSerializedRuleNums;
	}
}

static slim_int
TBONDIPromptCache_SerializeRules(TBONDIPromptCache *self, slim_byte* out_buf)
{
	slim_int i, storage_bit, storage_count;
	slim_word *d, *output;

	if (self->fPromptData == slim_nil) {
		SLIM_ASSERT(self->fSerializedRuleNums == 0);
		return SLIM_E_OK;
	}
	if (out_buf == slim_nil) {
		return SLIM_E_GENERIC;
	}

	storage_count = 0;
	d = slim_vhandle_locate(self->fPromptData);
	output = (slim_word*)out_buf;
	for (i = 0; i < self->fUsedCount; i++) {
		SLIM_ASSERT(d != slim_nil);
		SLIM_ASSERT(output != slim_nil);
		storage_bit = ((slim_word)*d) & BONDI_PROMPTCACHE_DATA_MASK_STORAGE;
		if (storage_bit != 0) {
			if (self->fSerializedRuleNums <= storage_count) {
				slim_vhandle_unlocate(self->fPromptData);
				return SLIM_E_GENERIC;
			}
			slim_memcpy(output, d, sizeof(slim_word));
			output++;
			storage_count++;
		}
		d++;
	}
	SLIM_ASSERT(self->fSerializedRuleNums == storage_count);
	slim_vhandle_unlocate(self->fPromptData);

	return SLIM_E_OK;
}

slim_int
TBONDIPromptCache_SerializeStorage(TBONDIPromptCache *self, TBONDIPromptStorageCookie *inout_cookie, slim_char *out_buf, slim_int in_len, slim_int *out_len)
{
	slim_int offset, ret;

	SLIM_ASSERT(inout_cookie != slim_nil);
	SLIM_ASSERT(inout_cookie->fType == SLIM_BONDI_PROMPTSTORAGE_COOKIE_TYPE_SAVE);

	ret = SLIM_E_GENERIC;
	offset = 0;

	switch (inout_cookie->fState) {
	case SLIM_BONDI_PROMPTSTORAGE_COOKIE_STATE_NONE:
	case SLIM_BONDI_PROMPTSTORAGE_COOKIE_STATE_RULENUMS:
		if (1 + BONDI_PREF_PROMPTSTORAGE_ENTRY_DATA_SIZE > in_len - offset) {
			/* TODO: this implementation does not support blocking */
			SLIM_ASSERT(slim_false);
			ret = SLIM_E_GENERIC;
			break;
		}
		*(out_buf + offset) = BONDI_PREF_PROMPTSTORAGE_PREFERENCE_SEPARATOR;
		offset += 1;
		inout_cookie->fSize = TBONDIPromptCache_SerializedStorageSize(self);
		SLIM_ASSERT(inout_cookie->fSize <= SLIM_CONFIG_BONDI_PREF_SIZE);
		SLIM_POKE_32_BE_UA(out_buf + offset, inout_cookie->fSize);
		offset += BONDI_PREF_PROMPTSTORAGE_ENTRY_DATA_SIZE;
		*out_len = offset;
		inout_cookie->fState = SLIM_BONDI_PROMPTSTORAGE_COOKIE_STATE_RULE;
		/* fall through */
	case SLIM_BONDI_PROMPTSTORAGE_COOKIE_STATE_RULE:
		if (inout_cookie->fSize - inout_cookie->fRemain > in_len - offset) {
			/* TODO: this implementation does not support blocking */
			SLIM_ASSERT(slim_false);
			ret = SLIM_E_GENERIC;
			break;
		}
		ret = TBONDIPromptCache_SerializeRules(self, out_buf + offset);
		if (ret != SLIM_E_OK) {
			break;
		}
		offset += inout_cookie->fSize - inout_cookie->fRemain;
		inout_cookie->fRemain = 0;
		*out_len = offset;
		ret = SLIM_E_OK;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return ret;
}

slim_int
TBONDIPromptCache_DeserializeStorage(TBONDIPromptCache *self, TBONDIPromptStorageCookie *inout_cookie, slim_char *in_buf, slim_int in_len, slim_int *out_len)
{
	slim_int readsize, offset, ret;
	slim_char *buf;

	SLIM_ASSERT(inout_cookie != slim_nil);
	SLIM_ASSERT(inout_cookie->fType == SLIM_BONDI_PROMPTSTORAGE_COOKIE_TYPE_LOAD);

	buf = in_buf;
	readsize = in_len;
	offset = 0;
	ret = SLIM_E_GENERIC;

	switch (inout_cookie->fState) {
	case SLIM_BONDI_PROMPTSTORAGE_COOKIE_STATE_NONE:
		if (*(buf + offset++) != BONDI_PREF_PROMPTSTORAGE_PREFERENCE_SEPARATOR) {
			SLIM_ASSERT(slim_false);
			ret = SLIM_E_GENERIC;
			goto exit;
		}
		if (offset == readsize) {
			inout_cookie->fState = SLIM_BONDI_PROMPTSTORAGE_COOKIE_STATE_RULENUMS;
			ret = SLIM_E_WOULDBLOCK;
			break;
		}
	case SLIM_BONDI_PROMPTSTORAGE_COOKIE_STATE_RULENUMS:
		if (readsize - offset < BONDI_PREF_PROMPTSTORAGE_ENTRY_DATA_SIZE - inout_cookie->fRemain) {
			slim_memcpy((slim_byte*)&inout_cookie->fLoadBuf + inout_cookie->fRemain, buf + offset,
					readsize - offset);
			inout_cookie->fState = SLIM_BONDI_PROMPTSTORAGE_COOKIE_STATE_RULENUMS;
			inout_cookie->fRemain += readsize - offset;
			offset = readsize;
			ret = SLIM_E_WOULDBLOCK;
			break;
		}
		slim_memcpy((slim_byte*)&inout_cookie->fLoadBuf + inout_cookie->fRemain, buf + offset,
				BONDI_PREF_PROMPTSTORAGE_ENTRY_DATA_SIZE - inout_cookie->fRemain);
		offset += BONDI_PREF_PROMPTSTORAGE_ENTRY_DATA_SIZE - inout_cookie->fRemain;
		inout_cookie->fRemain = 0;

		inout_cookie->fSize = SLIM_PEEK_32_BE_UA((&inout_cookie->fLoadBuf));
		SLIM_ASSERT(inout_cookie->fSize >= 0);
		if (SLIM_CONFIG_BONDI_PREF_SIZE < inout_cookie->fSize) {
			offset = readsize;
			ret = SLIM_E_OK;
			break;
		}
		inout_cookie->fReadSize = 0;
		if (offset >= readsize) {
			inout_cookie->fState = SLIM_BONDI_PROMPTSTORAGE_COOKIE_STATE_RULE;
			ret = SLIM_E_WOULDBLOCK;
			break;
		}
		/* fall through */
	case SLIM_BONDI_PROMPTSTORAGE_COOKIE_STATE_RULE:
		while (offset < readsize) {
			if (readsize - offset < BONDI_PREF_PROMPTSTORAGE_ENTRY_DATA_SIZE - inout_cookie->fRemain) {
				slim_memcpy((slim_byte*)&inout_cookie->fLoadBuf + inout_cookie->fRemain, buf + offset,
						readsize - offset);
				inout_cookie->fState = SLIM_BONDI_PROMPTSTORAGE_COOKIE_STATE_RULE;
				inout_cookie->fRemain += readsize - offset;
				offset = readsize;
				break;
			}
			slim_memcpy((slim_byte*)&inout_cookie->fLoadBuf + inout_cookie->fRemain, buf + offset,
					BONDI_PREF_PROMPTSTORAGE_ENTRY_DATA_SIZE - inout_cookie->fRemain);
			offset += BONDI_PREF_PROMPTSTORAGE_ENTRY_DATA_SIZE - inout_cookie->fRemain;
			inout_cookie->fReadSize += BONDI_PREF_PROMPTSTORAGE_ENTRY_DATA_SIZE - inout_cookie->fRemain;
			inout_cookie->fRemain = 0;

			ret = TBONDIPromptCache_CopyPromptResultFromBuffer(self, 1, (slim_byte*)&inout_cookie->fLoadBuf);
			if (ret != SLIM_E_OK) {
				goto exit;
			}
		}
		ret = SLIM_E_WOULDBLOCK;
		if (inout_cookie->fSize <= inout_cookie->fReadSize) {
			SLIM_ASSERT(inout_cookie->fSize == inout_cookie->fReadSize);
			inout_cookie->fRemain = 0;
			ret = SLIM_E_OK;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		ret = SLIM_E_GENERIC;
		break;
	}
exit:
	*out_len = offset;
	return ret;
}

/*  UnitTest   */

#ifdef SLIM_CONFIG_DEBUG_WIDGET_BONDI_PROMPTCACHE

void
TBONDIPromptCache_TEST()
{
	TBONDIPromptCache promptcache;
	slim_int result, val;
	TBONDISecurityPromptCacheInfo *info;
	slim_int num, size;
	slim_byte *buf;
	slim_bool changed;

	TBONDIPromptCache_Initialize(&promptcache);

	result = TBONDIPromptCache_IsStorageChanged(&promptcache, &changed);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(changed == slim_false);
	result = TBONDIPromptCache_SetPromptResult(&promptcache, (slim_pix)1, SLIM_BONDIPOLICY_RESULT_PERMIT, slim_false);
	SLIM_ASSERT(result == SLIM_E_OK);
	result = TBONDIPromptCache_FindPromptResult(&promptcache, (slim_pix)1, &val);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(val == SLIM_BONDIPOLICY_RESULT_PERMIT);
	result = TBONDIPromptCache_IsStorageChanged(&promptcache, &changed);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(changed == slim_false);

	result = TBONDIPromptCache_SetPromptResult(&promptcache, (slim_pix)127, SLIM_BONDIPOLICY_RESULT_DENY, slim_false);
	SLIM_ASSERT(result == SLIM_E_OK);
	result = TBONDIPromptCache_FindPromptResult(&promptcache, (slim_pix)127, &val);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(val == SLIM_BONDIPOLICY_RESULT_DENY);

	TBONDIPromptCache_ClearPromptData(&promptcache);
	result = TBONDIPromptCache_IsStorageChanged(&promptcache, &changed);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(changed == slim_false);


	result = TBONDIPromptCache_SetPromptResult(&promptcache, (slim_pix)1, SLIM_BONDIPOLICY_RESULT_PERMIT, slim_true);
	SLIM_ASSERT(result == SLIM_E_OK);
	result = TBONDIPromptCache_FindPromptResult(&promptcache, (slim_pix)1, &val);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(val == SLIM_BONDIPOLICY_RESULT_PERMIT);
	result = TBONDIPromptCache_IsStorageChanged(&promptcache, &changed);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(changed == slim_true);

	result = TBONDIPromptCache_SetPromptResult(&promptcache, (slim_pix)2, SLIM_BONDIPOLICY_RESULT_PERMIT, slim_false);
	SLIM_ASSERT(result == SLIM_E_OK);
	result = TBONDIPromptCache_FindPromptResult(&promptcache, (slim_pix)2, &val);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(val == SLIM_BONDIPOLICY_RESULT_PERMIT);

	result = TBONDIPromptCache_SetPromptResult(&promptcache, (slim_pix)127, SLIM_BONDIPOLICY_RESULT_DENY, slim_true);
	SLIM_ASSERT(result == SLIM_E_OK);
	result = TBONDIPromptCache_FindPromptResult(&promptcache, (slim_pix)127, &val);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(val == SLIM_BONDIPOLICY_RESULT_DENY);

	result = TBONDIPromptCache_PromptCacheInfo(&promptcache, &info, &num);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(num == 3);

	SLIM_ASSERT((info + 0)->fRulePix == 1);
	SLIM_ASSERT((info + 0)->fSettingType == 1);
	SLIM_ASSERT((info + 0)->fSelectedRuleResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	SLIM_ASSERT((info + 1)->fRulePix == 2);
	SLIM_ASSERT((info + 1)->fSettingType == 0);
	SLIM_ASSERT((info + 1)->fSelectedRuleResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	SLIM_ASSERT((info + 2)->fRulePix == 127);
	SLIM_ASSERT((info + 2)->fSettingType == 1);
	SLIM_ASSERT((info + 2)->fSelectedRuleResult == SLIM_BONDIPOLICY_RESULT_DENY);


	size = TBONDIPromptCache_SerializedStorageSize(&promptcache);
	SLIM_ASSERT(size == 2 * BONDI_PREF_PROMPTSTORAGE_ENTRY_DATA_SIZE);

	buf = (slim_byte*)slim_memory_alloc(size);
	result = TBONDIPromptCache_SerializeRules(&promptcache, buf);
	SLIM_ASSERT(result == SLIM_E_OK);

	TBONDIPromptCache_ClearPromptData(&promptcache);
	result = TBONDIPromptCache_IsStorageChanged(&promptcache, &changed);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(changed == slim_true);

	TBONDIPromptCache_Finalize(&promptcache);
	TBONDIPromptCache_Initialize(&promptcache);
	SLIM_ASSERT(result == SLIM_E_OK);
	result = TBONDIPromptCache_IsStorageChanged(&promptcache, &changed);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(changed == slim_false);

	num = size / BONDI_PREF_PROMPTSTORAGE_ENTRY_DATA_SIZE;
	result = TBONDIPromptCache_CopyPromptResultFromBuffer(&promptcache, num, buf);
	SLIM_ASSERT(result == SLIM_E_OK);
	result = TBONDIPromptCache_IsStorageChanged(&promptcache, &changed);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(changed == slim_false);

	slim_memory_free(info);
	result = TBONDIPromptCache_PromptCacheInfo(&promptcache, &info, &num);
	SLIM_ASSERT(result == SLIM_E_OK);
	SLIM_ASSERT(num == 2);

	SLIM_ASSERT((info + 0)->fRulePix == 1);
	SLIM_ASSERT((info + 0)->fSettingType == 1);
	SLIM_ASSERT((info + 0)->fSelectedRuleResult == SLIM_BONDIPOLICY_RESULT_PERMIT);
	SLIM_ASSERT((info + 1)->fRulePix == 127);
	SLIM_ASSERT((info + 1)->fSettingType == 1);
	SLIM_ASSERT((info + 1)->fSelectedRuleResult == SLIM_BONDIPOLICY_RESULT_DENY);

	slim_memory_free(buf);
	slim_memory_free(info);
	TBONDIPromptCache_Finalize(&promptcache);
}

#endif /* SLIM_CONFIG_DEBUG_WIDGET_BONDI_PROMPTCACHE */

#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
