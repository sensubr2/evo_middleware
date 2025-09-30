/*
	wvrsc.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WAVE_RESOURCE_H
#define SLIM_WAVE_RESOURCE_H

SLIM_BEGIN_C_LINKAGE

enum {
	WAVE_RESOURCE_TYPE_STRING = 0,
	WAVE_RESOURCE_TYPE_BITMAP,
	WAVE_RESOURCE_TYPE_DIALOGITEM,
	WAVE_RESOURCE_TYPE_DIALOG,
	WAVE_RESOURCE_TYPE_MENUITEM,
	WAVE_RESOURCE_TYPE_MENU,
	WAVE_RESOURCE_TYPE_ACCELERATORS,
	WAVE_RESOURCE_TYPE_STYLE,
	WAVE_RESOURCE_TYPE_SKIN,
	WAVE_RESOURCE_TYPE_GIF,
	WAVE_RESOURCE_TYPE_PNG,
	WAVE_RESOURCE_TYPE_APPSTYLE,
	WAVE_RESOURCE_TYPE_EXT_DIALOG,
	WAVE_RESOURCE_SYSTEM_TYPES,


	WAVE_RESROUCE_TYPE_EXTEND = 0x10000,
	WAVE_RESROUCE_TYPE_USER = 0x20000,
	WAVE_RESOURCE_TYPES
};


struct TProgramableDialog_ {
	slim_int fBaseDialogId;
	slim_int fCaptonStr ;			/*caption*/
									/*if no change -1*/
	slim_int  fNumItems;			/*item count */
	slim_int  fReplaceData[2];		/*ITEM ID,STRING ID,,,,,*/
									/*real size2*fNumItems */
};
typedef struct TProgramableDialog_ TProgramableDialog;



typedef TOpaqueList TResourceChainList;
struct TResourceChain_ {
#ifdef WAVE_RESOURCE_STATIC
	slim_int fLanguage;
#else
	slim_int fLanguage;
	TResourceChainList fChain;
#endif
	TWave *fWave;

	TWWWPixelMapClassPool *fWWWPixelMapClassPool;
	slim_int	fPixelMapType;
	slim_int	fPixelMapTypeA;
};
typedef struct TResourceChain_ TResourceChain;

enum {
	WAVE_RESOURCE_FLAGS
};


#ifdef WAVE_RESOURCE_STATIC

#define waveResourceInitialize(a, b) 0
#define waveResourceFinalize(a)

#define	TResourceChain_Initialize(a)
#define TResourceChain_Finalize(a)
#define TResourceChain_Link(a,b) (SLIM_ASSERT_MSG(slim_false, "ResourceChain Link feature isn't supported."))
#define	TResourceChain_Unlink(a,b) (SLIM_ASSERT_MSG(slim_false, "ResourceChain Link feature isn't supported."))
#define	TResourceChain_ItemReference(a,type,id,len,byteorder) 0
#define TResourceChain_SetPixelMapInfo(a, classe, pixelmap_type, pixelmap_type_a)	0

extern TResourceChain gSystemResourceChain;
#define waveResourceSystemChain() &gSystemResourceChain
#ifdef WAVE_RESOURCE_MULTI_LANGUAGE
#define	TResourceChain_SelectLanguage(a,b) ((a)->fLanguage = b)
#else
#define	TResourceChain_SelectLanguage(a,b)
#endif

/* util */
#ifdef WAVE_RESOURCE_MULTI_LANGUAGE
#define	GetRscObject(type, id, sz, endian) (sz = sizeof((id)[(waveResourceSystemChain())->fLanguage]), endian = 0, (id)[waveResourceSystemChain()->fLanguage])
#define GetText(id) (id)[(waveResourceSystemChain())->fLanguage]
#define	GetDialogTemplate(id) (id)[(waveResourceSystemChain())->fLanguage]
#define	DeleteDialogTemplate(x)
#define	GetMenuTemplate(id) (id)[(waveResourceSystemChain())->fLanguage]
#define	DeleteMenuTemplate(x)
#define	GetAccelerators(id) (id)[(waveResourceSystemChain())->fLanguage]
#define	DeleteAccelerators(x)
#define	GetPixelMap(id, pixmap) (GetPixelMapSub((id)[(waveResourceSystemChain())->fLanguage], (pixmap), 0) == slim_nil ? slim_false : slim_true)
#define	GetPixelMapHandle(id) ((slim_handle)GetPixelMapSub((id)[(waveResourceSystemChain())->fLanguage], slim_nil, 0))
#define	DeletePixelMapHandle(pixmap) (TWWWPixelMap_Finalize(slim_handle_lock(pixmap)), slim_handle_unlock(pixmap), slim_handle_free(pixmap))
#define	GetStyle(id, psz) (*psz = sizeof((id)[(waveResourceSystemChain())->fLanguage]), (id##_STYLE)[(waveResourceSystemChain())->fLanguage])
#define	DeleteStyle(style)
#define	GetSkin(id, psz) (*psz = sizeof((id)[(waveResourceSystemChain())->fLanguage]), (id##_SKIN)[(waveResourceSystemChain())->fLanguage])
#define	DeleteSkin(style)
#define	GetAppStyle(id, psz) (*psz = sizeof((id)[(waveResourceSystemChain())->fLanguage]), (id)[(waveResourceSystemChain())->fLanguage])
#define	DeleteAppStyle(data)
#else /* !WAVE_RESOURCE_MULTI_LANGUAGE */
#define GetRscObject(type, id, sz, endian) (sz = sizeof(id), endian = 0, id)
#define GetText(id) (id)
#define GetDialogTemplate(id) &(id)
#define	DeleteDialogTemplate(x)
#define	GetMenuTemplate(id) (id)
#define	DeleteMenuTemplate(x)
#define	GetAccelerators(id) (id)
#define	DeleteAccelerators(x)
#define	GetPixelMap(id, pixmap) (GetPixelMapSub((id), (pixmap), 0) == slim_nil ? slim_false : slim_true)
#define	GetPixelMapHandle(id) ((slim_handle)GetPixelMapSub((id), slim_nil, 0))
#define	DeletePixelMapHandle(pixmap) (TWWWPixelMap_Finalize(slim_handle_lock(pixmap)), slim_handle_unlock(pixmap), slim_handle_free(pixmap), 0)
#define	GetStyle(id, psz) (*psz = sizeof(id), id)
#define	DeleteStyle(style)
#define	GetSkin(id, psz) (*psz = sizeof(id), id)
#define	DeleteSkin(style)
#define	GetAppStyle(id, psz) (*psz = sizeof(id), id)
#define	DeleteAppStyle(data)
#endif /* !WAVE_RESOURCE_MULTI_LANGUAGE */
TWWWPixelMap *GetPixelMapSub(TPixelMapResource *in_resource, TWWWPixelMap *out_dest);

#else /* !WAVE_RESOURCE_STATIC */

enum {
	WAVE_RESOURCE_LANGSET_ANON = -1,

	WAVE_RESOURCE_LANGSET_AFRIKAANS,
	WAVE_RESOURCE_LANGSET_ALBANIAN,
	WAVE_RESOURCE_LANGSET_ARABIC,
	WAVE_RESOURCE_LANGSET_BASQUE,
	WAVE_RESOURCE_LANGSET_BULGARIAN,
	WAVE_RESOURCE_LANGSET_BYELORUSSIAN,
	WAVE_RESOURCE_LANGSET_CATALAN,
	WAVE_RESOURCE_LANGSET_CHINESE,
	WAVE_RESOURCE_LANGSET_CHINESE_HONGKONG,
	WAVE_RESOURCE_LANGSET_CHINESE_SIMPLIFIED,
	WAVE_RESOURCE_LANGSET_CHINESE_SINGAPORE,
	WAVE_RESOURCE_LANGSET_CHINESE_TRADITIONAL,
	WAVE_RESOURCE_LANGSET_CROATIAN,
	WAVE_RESOURCE_LANGSET_CZECH,
	WAVE_RESOURCE_LANGSET_DANISH,
	WAVE_RESOURCE_LANGSET_DUTCH,
	WAVE_RESOURCE_LANGSET_DUTCH_BELGIAN,
	WAVE_RESOURCE_LANGSET_ENGLISH,
	WAVE_RESOURCE_LANGSET_ENGLISH_AUS,
	WAVE_RESOURCE_LANGSET_ENGLISH_CAN,
	WAVE_RESOURCE_LANGSET_ENGLISH_EIRE,
	WAVE_RESOURCE_LANGSET_ENGLISH_NZ,
	WAVE_RESOURCE_LANGSET_ENGLISH_UK,
	WAVE_RESOURCE_LANGSET_ENGLISH_US,
	WAVE_RESOURCE_LANGSET_ESTONIAN,
	WAVE_RESOURCE_LANGSET_FINNISH,
	WAVE_RESOURCE_LANGSET_FRENCH,
	WAVE_RESOURCE_LANGSET_FRENCH_BELGIAN,
	WAVE_RESOURCE_LANGSET_FRENCH_CANADIAN,
	WAVE_RESOURCE_LANGSET_FRENCH_SWISS,
	WAVE_RESOURCE_LANGSET_GERMAN,
	WAVE_RESOURCE_LANGSET_GERMAN_AUSTRIAN,
	WAVE_RESOURCE_LANGSET_GERMAN_SWISS,
	WAVE_RESOURCE_LANGSET_GREEK,
	WAVE_RESOURCE_LANGSET_HEBREW,
	WAVE_RESOURCE_LANGSET_HUNGARIAN,
	WAVE_RESOURCE_LANGSET_ICELANDIC,
	WAVE_RESOURCE_LANGSET_INDONESIAN,
	WAVE_RESOURCE_LANGSET_ITALIAN,
	WAVE_RESOURCE_LANGSET_ITALIAN_SWISS,
	WAVE_RESOURCE_LANGSET_JAPANESE,
	WAVE_RESOURCE_LANGSET_KOREAN,
	WAVE_RESOURCE_LANGSET_LATVIAN,
	WAVE_RESOURCE_LANGSET_LITHUANIAN,
	WAVE_RESOURCE_LANGSET_NORWEGIAN,
	WAVE_RESOURCE_LANGSET_NORWEGIAN_BOKMAL,
	WAVE_RESOURCE_LANGSET_NORWEGIAN_NYNORSK,
	WAVE_RESOURCE_LANGSET_POLISH,
	WAVE_RESOURCE_LANGSET_PORTUGUESE,
	WAVE_RESOURCE_LANGSET_PORTUGUESE_BRAZILIAN,
	WAVE_RESOURCE_LANGSET_ROMANIAN,
	WAVE_RESOURCE_LANGSET_RUSSIAN,
	WAVE_RESOURCE_LANGSET_SLOVAK,
	WAVE_RESOURCE_LANGSET_SLOVENIAN,
	WAVE_RESOURCE_LANGSET_SORBIAN,
	WAVE_RESOURCE_LANGSET_SPANISH,
	WAVE_RESOURCE_LANGSET_SPANISH_MEXICAN,
	WAVE_RESOURCE_LANGSET_SPANISH_MODERN,
	WAVE_RESOURCE_LANGSET_SWEDISH,
	WAVE_RESOURCE_LANGSET_THAI,
	WAVE_RESOURCE_LANGSET_TURKISH,
	WAVE_RESOURCE_LANGSET_UKRAINIAN,

	WAVE_RESOURCE_LANGSETS
};

slim_handle waveResourceInitialize(slim_int in_length, const slim_byte *in_image);
void waveResourceFinalize(slim_handle in_handle);

void TResourceChain_Initialize(TResourceChain *in_chain);
void TResourceChain_Finalize(TResourceChain *in_chain);
void TResourceChain_Link(TResourceChain *in_chain, slim_handle in_handle);
void TResourceChain_Unlink(TResourceChain *in_chain, slim_handle in_handle);
void TResourceChain_SelectLanguage(TResourceChain *in_chain, slim_int in_langset);
void TResourceChain_SetPixelMapInfo(TResourceChain *in_chain, TWWWPixelMapClassPool *in_class, slim_int in_pixelmap_type, slim_int in_pixelmap_type_a);

slim_opaque TResourceChain_ItemReference(TResourceChain *in_chain, slim_int in_type, slim_int in_id, slim_int *out_length, slim_int *out_byteorder);
slim_int TResourceChain_EnumItems(TResourceChain *in_chain, slim_int in_type, slim_int in_id);

TResourceChain *waveResourceSystemChain(void);

/* util */
slim_opaque GetRscObject(slim_int in_type, slim_int in_id, slim_int *out_len, slim_int *out_endian);
slim_char *GetText(slim_int in_id);
TDialogTemplate *GetDialogTemplate(slim_int in_id);
void DeleteDialogTemplate(TDialogTemplate *in_tmpl);
TMenuTemplate *GetMenuTemplate(slim_int in_id);
void DeleteMenuTemplate(TMenuTemplate *in_tmpl);
TAccelerator *GetAccelerators(slim_int in_id);
void DeleteAccelerators(TAccelerator *in_tmpl);
TWWWPixelMap *GetPixelMapSub(TPixelMapResource *in_resource, TWWWPixelMap *out_dest);
slim_bool GetPixelMap(slim_int in_id, TWWWPixelMap *out_dest);
slim_handle GetPixelMapHandle(slim_int in_id);
void DeletePixelMapHandle(slim_handle in_handle);
slim_opaque GetStyle(slim_int in_id, slim_int *out_sz);
void DeleteStyle(slim_opaque in_style);
slim_opaque GetSkin(slim_int in_id, slim_int *out_sz);
void DeleteSkin(slim_opaque in_style);
slim_opaque GetAppStyle(slim_int in_id, slim_int *out_sz);
void DeleteAppStyle(slim_opaque in_style);

#endif /* !WAVE_RESOURCE_STATIC */

SLIM_END_C_LINKAGE

#endif /* !SLIM_WAVE_RESOURCE_H */
