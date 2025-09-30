/*
	slim_util_linkbuf_test.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/cehtml/linkbuf.h>

#define TEST_BASE_STRING	(SLIM_T("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-=~\x04"))
#define TEST_STRING_LEN		(3 * SLIM_UTIL_LISTBUF_BLOCK_LEN + 250)
#define TEST_SEARCH_CHAR	(SLIM_C('\x04'))
#define TEST_PRINT(s, b)	(SLIM_DP(("%s:%s", (s), ((b)?"OK":"NG"))))
static slim_byte gSlimLinkBuffer_TestStr[TEST_STRING_LEN];

void
TLinkBuffer_Test(){
	
	slim_int i, test_string_len;
	
	/*テスト準備*/
	test_string_len = slim_strlen(TEST_BASE_STRING);
	for (i = 0; i < TEST_STRING_LEN / test_string_len; i++) {
		slim_memcpy(&gSlimLinkBuffer_TestStr[test_string_len * i], TEST_BASE_STRING, test_string_len);
	}
	if (TEST_STRING_LEN % test_string_len != 0) {
		slim_memcpy(&gSlimLinkBuffer_TestStr[test_string_len * i], TEST_BASE_STRING, test_string_len % TEST_STRING_LEN);
	}
	
	{/*正常系*/
		TLinkBuffer test_link_buffer;
		slim_int cnt, tmp_length, tmp_length2, tmp_length3, char_len, tmp_length4;
		/*slim_int cnt2;*/
		slim_byte *tmp;
		TString str;

		TEST_PRINT("initializeing", TLinkBuffer_Initialize(&test_link_buffer) == slim_true);
		
		/*SLIM_UTIL_LISTBUF_BLOCK_LENより少ない文字数のデータが取れるか？*/
		tmp_length = (SLIM_UTIL_LISTBUF_BLOCK_LEN - 350);
		TEST_PRINT("write short string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, tmp_length) == tmp_length);

		/**/
		TEST_PRINT("find *", TLinkBuffer_FindChar(&test_link_buffer, SLIM_C('*')) == 0);
		TEST_PRINT("find SEARCH char", (char_len = TLinkBuffer_FindChar(&test_link_buffer, TEST_SEARCH_CHAR)) == 66);

		tmp = slim_memory_zeroalloc(char_len +  1);
		TEST_PRINT("Read short string", TLinkBuffer_Read(&test_link_buffer, tmp, char_len) == 66);
		slim_memory_free(tmp);
		
		cnt = 0;
		char_len = TLinkBuffer_FindChar(&test_link_buffer, TEST_SEARCH_CHAR);
		tmp = slim_memory_zeroalloc(char_len +  1);
		while(0 != TLinkBuffer_Read(&test_link_buffer, tmp, char_len)){
			cnt ++;
			slim_memory_free(tmp);
			char_len = TLinkBuffer_FindChar(&test_link_buffer, TEST_SEARCH_CHAR);
			tmp = slim_memory_zeroalloc(char_len +  1);
		}
		slim_memory_free(tmp);
		TEST_PRINT("Search All Char and Read", cnt == (tmp_length / 66 - 1));

		/*SLIM_UTIL_LISTBUF_BLOCK_LENより大きなサイズ(全て)が取れるか？*/
		tmp_length2 = (SLIM_UTIL_LISTBUF_BLOCK_LEN * 2 + 250);
		TEST_PRINT("write long string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, tmp_length2) == tmp_length2);
		tmp_length3 = (SLIM_UTIL_LISTBUF_BLOCK_LEN);
		TEST_PRINT("write midium string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, tmp_length3) == tmp_length3);

		tmp_length4 = test_link_buffer.fLastOffset - test_link_buffer.fFirstOffset;
		tmp = slim_memory_zeroalloc(tmp_length4 + 1);
		TEST_PRINT("read all string", TLinkBuffer_Read(&test_link_buffer, tmp, tmp_length4) == tmp_length4);
		slim_memory_free(tmp);

		/*大きなサイズを少しずつ取れるか？*/
		tmp_length2 = (SLIM_UTIL_LISTBUF_BLOCK_LEN * 2 + 250);
		TEST_PRINT("write long string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, tmp_length2) == tmp_length2);
		tmp_length3 = (SLIM_UTIL_LISTBUF_BLOCK_LEN);
		TEST_PRINT("write midium string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, tmp_length3) == tmp_length3);

		cnt = 0;
		char_len = TLinkBuffer_FindChar(&test_link_buffer, TEST_SEARCH_CHAR);
		tmp = slim_memory_zeroalloc(char_len +  1);
		while(0 != TLinkBuffer_Read(&test_link_buffer, tmp, char_len)){
			cnt ++;
			slim_memory_free(tmp);
			char_len = TLinkBuffer_FindChar(&test_link_buffer, TEST_SEARCH_CHAR);
			tmp = slim_memory_zeroalloc(char_len +  1);
		}
		slim_memory_free(tmp);
		TEST_PRINT("get all little data in Big data", cnt == (tmp_length2 / 66 + tmp_length3 / 66));
		
		/*大きなサイズを大きく何回かに分けて取れるか？*/
		tmp_length2 = (SLIM_UTIL_LISTBUF_BLOCK_LEN * 2 + 250);
		TEST_PRINT("write long string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, tmp_length2) == tmp_length2);
		TEST_PRINT("write very short string", TLinkBuffer_Write(&test_link_buffer, SLIM_T("_"), 1) == 1);
		tmp_length3 = (SLIM_UTIL_LISTBUF_BLOCK_LEN);
		TEST_PRINT("write midium string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, tmp_length3) == tmp_length3);
		TEST_PRINT("write very short string", TLinkBuffer_Write(&test_link_buffer, SLIM_T("_"), 1) == 1);

		cnt = 0;
		char_len = TLinkBuffer_FindChar(&test_link_buffer, SLIM_C('_'));
		tmp = slim_memory_zeroalloc(char_len +  1);
		while(0 != TLinkBuffer_Read(&test_link_buffer, tmp, char_len)){
			cnt ++;
			slim_memory_free(tmp);
			char_len = TLinkBuffer_FindChar(&test_link_buffer, SLIM_C('_'));
			tmp = slim_memory_zeroalloc(char_len +  1);
		}
		slim_memory_free(tmp);
		TEST_PRINT("Big two times read data", cnt == 2);

		/*チョッキリのサイズの書き込みの準備*/
		tmp_length4 = test_link_buffer.fLastOffset - test_link_buffer.fFirstOffset;
		tmp = slim_memory_zeroalloc(tmp_length4 + 1);
		TEST_PRINT("read all string", TLinkBuffer_Read(&test_link_buffer, tmp, tmp_length4) == tmp_length4);
		slim_memory_free(tmp);

		/*チョッキリのサイズの書き込み*/
		TEST_PRINT("write long string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, SLIM_UTIL_LISTBUF_BLOCK_LEN) == SLIM_UTIL_LISTBUF_BLOCK_LEN);
		TEST_PRINT("write midium string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, SLIM_UTIL_LISTBUF_BLOCK_LEN * 2) == (SLIM_UTIL_LISTBUF_BLOCK_LEN * 2));

		cnt = 0;
		char_len = TLinkBuffer_FindChar(&test_link_buffer, TEST_SEARCH_CHAR);
		tmp = slim_memory_zeroalloc(char_len +  1);
		while(0 != TLinkBuffer_Read(&test_link_buffer, tmp, char_len)){
			cnt ++;
			slim_memory_free(tmp);
			char_len = TLinkBuffer_FindChar(&test_link_buffer, TEST_SEARCH_CHAR);
			tmp = slim_memory_zeroalloc(char_len +  1);
		}
		slim_memory_free(tmp);
		TEST_PRINT("Big just size data read", cnt == 46);

		/*チョッキリのサイズの読み込みの準備*/
		tmp_length4 = test_link_buffer.fLastOffset - test_link_buffer.fFirstOffset;
		tmp = slim_memory_zeroalloc(tmp_length4 + 1);
		TEST_PRINT("read all string", TLinkBuffer_Read(&test_link_buffer, tmp, tmp_length4) == tmp_length4);
		slim_memory_free(tmp);

		/*チョッキリのサイズの読み込み1*/
		TEST_PRINT("write long string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, SLIM_UTIL_LISTBUF_BLOCK_LEN - 1) == (SLIM_UTIL_LISTBUF_BLOCK_LEN - 1));
		TEST_PRINT("write very short string", TLinkBuffer_Write(&test_link_buffer, SLIM_T("_"), 1) == 1);
		TEST_PRINT("write midium string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, SLIM_UTIL_LISTBUF_BLOCK_LEN * 2 - 1) == ((SLIM_UTIL_LISTBUF_BLOCK_LEN * 2) - 1));
		TEST_PRINT("write very short string", TLinkBuffer_Write(&test_link_buffer, SLIM_T("_"), 1) == 1);

		cnt = 0;
		char_len = TLinkBuffer_FindChar(&test_link_buffer, SLIM_C('_'));
		tmp = slim_memory_zeroalloc(char_len +  1);
		while(0 != TLinkBuffer_Read(&test_link_buffer, tmp, char_len)){
			cnt ++;
			slim_memory_free(tmp);
			char_len = TLinkBuffer_FindChar(&test_link_buffer, SLIM_C('_'));
			tmp = slim_memory_zeroalloc(char_len +  1);
		}
		slim_memory_free(tmp);
		TEST_PRINT("Big two times read just size data 1", cnt == 2);

		/*チョッキリのサイズの読み込み2*/
		TEST_PRINT("write long string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, SLIM_UTIL_LISTBUF_BLOCK_LEN) == (SLIM_UTIL_LISTBUF_BLOCK_LEN));
		TEST_PRINT("write very short string", TLinkBuffer_Write(&test_link_buffer, SLIM_T("_"), 1) == 1);
		TEST_PRINT("write midium string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, SLIM_UTIL_LISTBUF_BLOCK_LEN * 2) == ((SLIM_UTIL_LISTBUF_BLOCK_LEN * 2)));
		TEST_PRINT("write very short string", TLinkBuffer_Write(&test_link_buffer, SLIM_T("_"), 1) == 1);

		cnt = 0;
		char_len = TLinkBuffer_FindChar(&test_link_buffer, SLIM_C('_'));
		tmp = slim_memory_zeroalloc(char_len +  1);
		while(0 != TLinkBuffer_Read(&test_link_buffer, tmp, char_len)){
			cnt ++;
			slim_memory_free(tmp);
			char_len = TLinkBuffer_FindChar(&test_link_buffer, SLIM_C('_'));
			tmp = slim_memory_zeroalloc(char_len +  1);
		}
		slim_memory_free(tmp);
		TEST_PRINT("Big two times read just size data 2", cnt == 2);

		/*----------------------------TLinkBuffer_ReadString----------------------------*/

		/*SLIM_UTIL_LISTBUF_BLOCK_LENより少ない文字数のデータが取れるか？*/
		tmp_length = (SLIM_UTIL_LISTBUF_BLOCK_LEN - 350);
		TEST_PRINT("write short string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, tmp_length) == tmp_length);

		/**/
		TEST_PRINT("find *", TLinkBuffer_FindChar(&test_link_buffer, SLIM_C('*')) == 0);
		TEST_PRINT("find SEARCH char", (char_len = TLinkBuffer_FindChar(&test_link_buffer, TEST_SEARCH_CHAR)) == 66);

		str = TLinkBuffer_ReadString(&test_link_buffer, char_len);
		TEST_PRINT("Read short TString", TString_Length(str) == 66);
		TString_Delete(str);
		
		cnt = 0;
		char_len = TLinkBuffer_FindChar(&test_link_buffer, TEST_SEARCH_CHAR);
		str = TLinkBuffer_ReadString(&test_link_buffer, char_len);
		while(0 != TString_Length(str)){
			cnt ++;
			TString_Delete(str);
			char_len = TLinkBuffer_FindChar(&test_link_buffer, TEST_SEARCH_CHAR);
			str = TLinkBuffer_ReadString(&test_link_buffer, char_len);
		}
		TString_Delete(str);
		TEST_PRINT("Search All Char and Read TString", cnt == (tmp_length / 66 - 1));

		/*SLIM_UTIL_LISTBUF_BLOCK_LENより大きなサイズ(全て)が取れるか？*/
		tmp_length2 = (SLIM_UTIL_LISTBUF_BLOCK_LEN * 2 + 250);
		TEST_PRINT("write long string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, tmp_length2) == tmp_length2);
		tmp_length3 = (SLIM_UTIL_LISTBUF_BLOCK_LEN);
		TEST_PRINT("write midium string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, tmp_length3) == tmp_length3);

		tmp_length4 = test_link_buffer.fLastOffset - test_link_buffer.fFirstOffset;
		str = TLinkBuffer_ReadString(&test_link_buffer, tmp_length4);
		TEST_PRINT("read all TString", TString_Length(str) == tmp_length4);
		TString_Delete(str);

		/*大きなサイズを少しずつ取れるか？*/
		tmp_length2 = (SLIM_UTIL_LISTBUF_BLOCK_LEN * 2 + 250);
		TEST_PRINT("write long string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, tmp_length2) == tmp_length2);
		tmp_length3 = (SLIM_UTIL_LISTBUF_BLOCK_LEN);
		TEST_PRINT("write midium string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, tmp_length3) == tmp_length3);

		cnt = 0;
		char_len = TLinkBuffer_FindChar(&test_link_buffer, TEST_SEARCH_CHAR);
		str = TLinkBuffer_ReadString(&test_link_buffer, char_len);
		while(0 != TString_Length(str)){
			cnt ++;
			TString_Delete(str);
			char_len = TLinkBuffer_FindChar(&test_link_buffer, TEST_SEARCH_CHAR);
			str = TLinkBuffer_ReadString(&test_link_buffer, char_len);
		}
		TString_Delete(str);
		TEST_PRINT("get all little TString in Big data", cnt == (tmp_length2 / 66 + tmp_length3 / 66));
		
		/*大きなサイズを大きく何回かに分けて取れるか？*/
		tmp_length2 = (SLIM_UTIL_LISTBUF_BLOCK_LEN * 2 + 250);
		TEST_PRINT("write long string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, tmp_length2) == tmp_length2);
		TEST_PRINT("write very short string", TLinkBuffer_Write(&test_link_buffer, SLIM_T("_"), 1) == 1);
		tmp_length3 = (SLIM_UTIL_LISTBUF_BLOCK_LEN);
		TEST_PRINT("write midium string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, tmp_length3) == tmp_length3);
		TEST_PRINT("write very short string", TLinkBuffer_Write(&test_link_buffer, SLIM_T("_"), 1) == 1);

		cnt = 0;
		char_len = TLinkBuffer_FindChar(&test_link_buffer, SLIM_C('_'));
		str = TLinkBuffer_ReadString(&test_link_buffer, char_len);
		while(0 != TString_Length(str)){
			cnt ++;
			TString_Delete(str);
			char_len = TLinkBuffer_FindChar(&test_link_buffer, SLIM_C('_'));
			str = TLinkBuffer_ReadString(&test_link_buffer, char_len);
		}
		TString_Delete(str);
		TEST_PRINT("Big two times read TString", cnt == 2);

		/*チョッキリのサイズの書き込みの準備*/
		tmp_length4 = test_link_buffer.fLastOffset - test_link_buffer.fFirstOffset;
		str = TLinkBuffer_ReadString(&test_link_buffer, tmp_length4);
		TEST_PRINT("read all string", TLinkBuffer_Read(&test_link_buffer, tmp, tmp_length4) == tmp_length4);
		TString_Delete(str);

		/*チョッキリのサイズの書き込み*/
		TEST_PRINT("write long string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, SLIM_UTIL_LISTBUF_BLOCK_LEN) == SLIM_UTIL_LISTBUF_BLOCK_LEN);
		TEST_PRINT("write midium string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, SLIM_UTIL_LISTBUF_BLOCK_LEN * 2) == (SLIM_UTIL_LISTBUF_BLOCK_LEN * 2));

		cnt = 0;
		char_len = TLinkBuffer_FindChar(&test_link_buffer, TEST_SEARCH_CHAR);
		str = TLinkBuffer_ReadString(&test_link_buffer, char_len);
		while(0 != TString_Length(str)){
			cnt ++;
			TString_Delete(str);
			char_len = TLinkBuffer_FindChar(&test_link_buffer, TEST_SEARCH_CHAR);
			str = TLinkBuffer_ReadString(&test_link_buffer, char_len);
		}
		TString_Delete(str);
		TEST_PRINT("Big just size data read TString", cnt == 46);

		/*チョッキリのサイズの読み込みの準備*/
		tmp_length4 = test_link_buffer.fLastOffset - test_link_buffer.fFirstOffset;
		str = TLinkBuffer_ReadString(&test_link_buffer, tmp_length4);
		TEST_PRINT("read all string", TLinkBuffer_Read(&test_link_buffer, tmp, tmp_length4) == tmp_length4);
		TString_Delete(str);

		/*チョッキリのサイズの読み込み1*/
		TEST_PRINT("write long string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, SLIM_UTIL_LISTBUF_BLOCK_LEN - 1) == (SLIM_UTIL_LISTBUF_BLOCK_LEN - 1));
		TEST_PRINT("write very short string", TLinkBuffer_Write(&test_link_buffer, SLIM_T("_"), 1) == 1);
		TEST_PRINT("write midium string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, SLIM_UTIL_LISTBUF_BLOCK_LEN * 2 - 1) == ((SLIM_UTIL_LISTBUF_BLOCK_LEN * 2) - 1));
		TEST_PRINT("write very short string", TLinkBuffer_Write(&test_link_buffer, SLIM_T("_"), 1) == 1);

		cnt = 0;
		char_len = TLinkBuffer_FindChar(&test_link_buffer, SLIM_C('_'));
		str = TLinkBuffer_ReadString(&test_link_buffer, char_len);
		while(0 != TString_Length(str)){
			cnt ++;
			TString_Delete(str);
			char_len = TLinkBuffer_FindChar(&test_link_buffer, SLIM_C('_'));
			str = TLinkBuffer_ReadString(&test_link_buffer, char_len);
		}
		TString_Delete(str);
		TEST_PRINT("Big two times read just size TString 1", cnt == 2);

		/*チョッキリのサイズの読み込み2*/
		TEST_PRINT("write long string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, SLIM_UTIL_LISTBUF_BLOCK_LEN) == (SLIM_UTIL_LISTBUF_BLOCK_LEN));
		TEST_PRINT("write very short string", TLinkBuffer_Write(&test_link_buffer, SLIM_T("_"), 1) == 1);
		TEST_PRINT("write midium string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, SLIM_UTIL_LISTBUF_BLOCK_LEN * 2) == ((SLIM_UTIL_LISTBUF_BLOCK_LEN * 2)));
		TEST_PRINT("write very short string", TLinkBuffer_Write(&test_link_buffer, SLIM_T("_"), 1) == 1);

		cnt = 0;
		char_len = TLinkBuffer_FindChar(&test_link_buffer, SLIM_C('_'));
		str = TLinkBuffer_ReadString(&test_link_buffer, char_len);
		while(0 != TString_Length(str)){
			cnt ++;
			TString_Delete(str);
			char_len = TLinkBuffer_FindChar(&test_link_buffer, SLIM_C('_'));
			str = TLinkBuffer_ReadString(&test_link_buffer, char_len);
		}
		TString_Delete(str);
		TEST_PRINT("Big two times read just size TString 2", cnt == 2);

		/*-------------TLinkBuffer_MakeEmpty------------*/
		
		/*TLinkBuffer_MakeEmpty*/
		tmp_length2 = (SLIM_UTIL_LISTBUF_BLOCK_LEN * 2 + 250);
		TEST_PRINT("write long string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, tmp_length2) == tmp_length2);
		tmp_length3 = (SLIM_UTIL_LISTBUF_BLOCK_LEN);
		TEST_PRINT("write midium string", TLinkBuffer_Write(&test_link_buffer, gSlimLinkBuffer_TestStr, tmp_length3) == tmp_length3);

		TLinkBuffer_MakeEmpty(&test_link_buffer);

		str = TLinkBuffer_ReadString(&test_link_buffer, char_len);
		TEST_PRINT("TLinkBuffer_MakeEmpty()", TString_Length(str) == 0);
		TString_Delete(str);

		TLinkBuffer_Finalize(&test_link_buffer);
	}
}
