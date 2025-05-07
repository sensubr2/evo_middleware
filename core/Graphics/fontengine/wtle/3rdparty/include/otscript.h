/*****************************************************************************
 *
 *  otscript.h - OpenType scripts.
 *
 *  Copyright (C) 2002-2013, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef OTSCRIPT_H
#define OTSCRIPT_H

#include "tstag.h"

TS_BEGIN_HEADER

/******************************************************************************
 *
 *  Constant TsTag declarations and initializations of known OT script
 *  designations.
 *
 *  <GROUP opentype>
 */
#define TsTag_adlm TsMakeTag('a','d','l','m') /* Adlam                             */
#define TsTag_aghb TsMakeTag('a','g','h','b') /* Caucasian_Albanian                */
#define TsTag_ahom TsMakeTag('a','h','o','m') /* Ahom                              */  
#define TsTag_arab TsMakeTag('a','r','a','b') /* Arabic                            */
#define TsTag_armi TsMakeTag('a','r','m','i') /* Imperial Aramaic                  */
#define TsTag_armn TsMakeTag('a','r','m','n') /* Armenian                          */
#define TsTag_avst TsMakeTag('a','v','s','t') /* Avestan                           */
#define TsTag_bali TsMakeTag('b','a','l','i') /* Balinese                          */
#define TsTag_bamu TsMakeTag('b','a','m','u') /* Bamum                             */
#define TsTag_bass TsMakeTag('b','a','s','s') /* Bassa vah                         */
#define TsTag_batk TsMakeTag('b','a','t','k') /* Batak                             */
#define TsTag_beng TsMakeTag('b','e','n','g') /* Bengali                           */
#define TsTag_bhks TsMakeTag('b','h','k','s') /* Bhaiksuki                         */
#define TsTag_bng2 TsMakeTag('b','n','g','2') /* Bengali v.2                       */
#define TsTag_bopo TsMakeTag('b','o','p','o') /* Bopomofo                          */
#define TsTag_brah TsMakeTag('b','r','a','h') /* Brahmi                            */
#define TsTag_brai TsMakeTag('b','r','a','i') /* Braille                           */
#define TsTag_bugi TsMakeTag('b','u','g','i') /* Buginese                          */
#define TsTag_buhd TsMakeTag('b','u','h','d') /* Buhid                             */
#define TsTag_byzm TsMakeTag('b','y','z','m') /* Byzantine Music                   */
#define TsTag_cakm TsMakeTag('c','a','k','m') /* Chakma                            */
#define TsTag_cans TsMakeTag('c','a','n','s') /* Canadian Syllabics                */
#define TsTag_cari TsMakeTag('c','a','r','i') /* Carian                            */
#define TsTag_cham TsMakeTag('c','h','a','m') /* Cham                              */
#define TsTag_cher TsMakeTag('c','h','e','r') /* Cherokee                          */
#define TsTag_copt TsMakeTag('c','o','p','t') /* Coptic                            */
#define TsTag_cprt TsMakeTag('c','p','r','t') /* Cypriot Syllabary                 */
#define TsTag_cyrl TsMakeTag('c','y','r','l') /* Cyrillic                          */
#define TsTag_dev2 TsMakeTag('d','e','v','2') /* Devanagari v.2                    */
#define TsTag_deva TsMakeTag('d','e','v','a') /* Devanagari                        */
#define TsTag_DFLT TsMakeTag('D','F','L','T') /* Default                           */
#define TsTag_dsrt TsMakeTag('d','s','r','t') /* Deseret                           */
#define TsTag_dupl TsMakeTag('d','u','p','l') /* Duployan                          */
#define TsTag_egyp TsMakeTag('e','g','y','p') /* Egyptian hieroglyphs              */
#define TsTag_elba TsMakeTag('e','l','b','a') /* Elbasan                           */
#define TsTag_ethi TsMakeTag('e','t','h','i') /* Ethiopic                          */
#define TsTag_geor TsMakeTag('g','e','o','r') /* Georgian                          */
#define TsTag_gjr2 TsMakeTag('g','j','r','2') /* Gujarati v.2                      */
#define TsTag_glag TsMakeTag('g','l','a','g') /* Glagolitic                        */
#define TsTag_goth TsMakeTag('g','o','t','h') /* Gothic                            */
#define TsTag_gran TsMakeTag('g','r','a','n') /* Grantha                           */
#define TsTag_grek TsMakeTag('g','r','e','k') /* Greek                             */
#define TsTag_gujr TsMakeTag('g','u','j','r') /* Gujarati                          */
#define TsTag_gur2 TsMakeTag('g','u','r','2') /* Gurmukhi v.2                      */
#define TsTag_guru TsMakeTag('g','u','r','u') /* Gurmukhi                          */
#define TsTag_hatr TsMakeTag('h','a','t','r') /* Hatran                            */
#define TsTag_hang TsMakeTag('h','a','n','g') /* Hangul                            */
#define TsTag_hani TsMakeTag('h','a','n','i') /* CJK Ideographic                   */
#define TsTag_hano TsMakeTag('h','a','n','o') /* Hanunoo                           */
#define TsTag_hebr TsMakeTag('h','e','b','r') /* Hebrew                            */
#define TsTag_hluw TsMakeTag('h','l','u','w') /* Anatolian_Hieroglyphs             */
#define TsTag_hmng TsMakeTag('h','m','n','g') /* Pahawh_Hmong                      */
#define TsTag_hung TsMakeTag('h','u','n','g') /* Old_Hungarian                     */
#define TsTag_ital TsMakeTag('i','t','a','l') /* Old Italic                        */
#define TsTag_jamo TsMakeTag('j','a','m','o') /* Hangul Jamo                       */
#define TsTag_java TsMakeTag('j','a','v','a') /* Javanese                          */
#define TsTag_kali TsMakeTag('k','a','l','i') /* Kayah Li                          */
#define TsTag_kana TsMakeTag('k','a','n','a') /* Hiragana and Katakana             */
#define TsTag_khar TsMakeTag('k','h','a','r') /* Kharosthi                         */
#define TsTag_khmr TsMakeTag('k','h','m','r') /* Khmer                             */
#define TsTag_khoj TsMakeTag('k','h','o','j') /* Khojki                            */
#define TsTag_knd2 TsMakeTag('k','n','d','2') /* Kannada v.2                       */
#define TsTag_knda TsMakeTag('k','n','d','a') /* Kannada                           */
#define TsTag_kthi TsMakeTag('k','t','h','i') /* Kaithi                            */
#define TsTag_lana TsMakeTag('l','a','n','a') /* Tai Tham (Lanna)                  */
#define TsTag_lao  TsMakeTag('l','a','o',' ') /* Lao                               */
#define TsTag_latn TsMakeTag('l','a','t','n') /* Latin                             */
#define TsTag_lepc TsMakeTag('l','e','p','c') /* Lepcha                            */
#define TsTag_limb TsMakeTag('l','i','m','b') /* Limbu                             */
#define TsTag_lina TsMakeTag('l','i','n','a') /* Linear A                          */
#define TsTag_linb TsMakeTag('l','i','n','b') /* Linear B                          */
#define TsTag_lisu TsMakeTag('l','i','s','u') /* Lisu (Fraser)                     */
#define TsTag_lyci TsMakeTag('l','y','c','i') /* Lycian                            */
#define TsTag_lydi TsMakeTag('l','y','d','i') /* Lydian                            */
#define TsTag_mand TsMakeTag('m','a','n','d') /* Mandaic, Mandaean                 */
#define TsTag_math TsMakeTag('m','a','t','h') /* Mathematical Alphanumeric Symbols */
#define TsTag_mend TsMakeTag('m','e','n','d') /* Mende kikakui                     */
#define TsTag_merc TsMakeTag('m','e','r','c') /* Meroitic Cursive                  */
#define TsTag_mero TsMakeTag('m','e','r','o') /* Meroitic Hieroglyphs              */
#define TsTag_mroo TsMakeTag('m','r','o','o') /* Mro                               */
#define TsTag_palm TsMakeTag('p','a','l','m') /* Palmyrene                         */
#define TsTag_pauc TsMakeTag('p','a','u','c') /* Pau cin hau                       */
#define TsTag_plrd TsMakeTag('p','l','r','d') /* Pollard (Miao)                    */
#define TsTag_mlm2 TsMakeTag('m','l','m','2') /* Malayalam v.2                     */
#define TsTag_mahj TsMakeTag('m','a','h','j') /* Mahajani                          */
#define TsTag_mani TsMakeTag('m','a','n','i') /* Manichaean                        */
#define TsTag_marc TsMakeTag('m','a','r','c') /* Marchen                           */
#define TsTag_mlym TsMakeTag('m','l','y','m') /* Malayalam                         */
#define TsTag_modi TsMakeTag('m','o','d','i') /* Modi                              */
#define TsTag_mong TsMakeTag('m','o','n','g') /* Mongolian                         */
#define TsTag_mtei TsMakeTag('m','t','e','i') /* Meitei Mayek (Meithei, Meetei)    */
#define TsTag_mult TsMakeTag('m','u','l','t') /* Multani                           */
#define TsTag_musc TsMakeTag('m','u','s','c') /* Musical Symbols                   */
#define TsTag_mym2 TsMakeTag('m','y','m','2') /* Myanmar v.2                       */
#define TsTag_mymr TsMakeTag('m','y','m','r') /* Myanmar                           */
#define TsTag_narb TsMakeTag('n','a','r','b') /* Old_North_Arabian                 */
#define TsTag_nbat TsMakeTag('n','b','a','t') /* Nabataean                         */
#define TsTag_newa TsMakeTag('n','e','w','a') /* Newa                              */
#define TsTag_nko  TsMakeTag('n','k','o',' ') /* N'Ko                              */
#define TsTag_ogam TsMakeTag('o','g','a','m') /* Ogham                             */
#define TsTag_olck TsMakeTag('o','l','c','k') /* Ol Chiki                          */
#define TsTag_orkh TsMakeTag('o','r','k','h') /* Old Turkic, Orkhon Runic          */
#define TsTag_ory2 TsMakeTag('o','r','y','2') /* Odia v.2 (formerly Oriya v.2)     */
#define TsTag_orya TsMakeTag('o','r','y','a') /* Odia (formerly Oriya)             */
#define TsTag_osge TsMakeTag('o','s','g','e') /* Osage                             */
#define TsTag_osma TsMakeTag('o','s','m','a') /* Osmanya                           */
#define TsTag_phag TsMakeTag('p','h','a','g') /* Phags-pa                          */
#define TsTag_perm TsMakeTag('p','e','r','m') /* Old_Permic                        */
#define TsTag_phlp TsMakeTag('p','h','l','p') /* Psalter_Pahlavi                   */
#define TsTag_phli TsMakeTag('p','h','l','i') /* Inscriptional Pahlavi             */
#define TsTag_phnx TsMakeTag('p','h','n','x') /* Phoenician                        */
#define TsTag_prti TsMakeTag('p','r','t','i') /* Inscriptional Parthian            */
#define TsTag_rjng TsMakeTag('r','j','n','g') /* Rejang                            */
#define TsTag_runr TsMakeTag('r','u','n','r') /* Runic                             */
#define TsTag_samr TsMakeTag('s','a','m','r') /* Samaritan                         */
#define TsTag_sarb TsMakeTag('s','a','r','b') /* Old South Arabian                 */
#define TsTag_saur TsMakeTag('s','a','u','r') /* Saurashtra                        */
#define TsTag_sgnw TsMakeTag('s','g','n','w') /* SignWriting                       */
#define TsTag_shaw TsMakeTag('s','h','a','w') /* Shavian                           */
#define TsTag_shrd TsMakeTag('s','h','r','d') /* Sharada                           */
#define TsTag_sidd TsMakeTag('s','i','d','d') /* Siddham                           */
#define TsTag_sind TsMakeTag('s','i','n','d') /* Khudawadi                         */
#define TsTag_sinh TsMakeTag('s','i','n','h') /* Sinhala                           */
#define TsTag_sora TsMakeTag('s','o','r','a') /* Sora Sompeng                      */
#define TsTag_sund TsMakeTag('s','u','n','d') /* Sundanese                         */
#define TsTag_sylo TsMakeTag('s','y','l','o') /* Syloti Nagri                      */
#define TsTag_syrc TsMakeTag('s','y','r','c') /* Syriac                            */
#define TsTag_tagb TsMakeTag('t','a','g','b') /* Tagbanwa                          */
#define TsTag_takr TsMakeTag('t','a','k','r') /* Takri                             */
#define TsTag_tale TsMakeTag('t','a','l','e') /* Tai Le                            */
#define TsTag_talu TsMakeTag('t','a','l','u') /* New Tai Lue                       */
#define TsTag_taml TsMakeTag('t','a','m','l') /* Tamil                             */
#define TsTag_tang TsMakeTag('t','a','n','g') /* Tangut                             */
#define TsTag_tavt TsMakeTag('t','a','v','t') /* Tai Viet                          */
#define TsTag_tel2 TsMakeTag('t','e','l','2') /* Telugu v.2                        */
#define TsTag_telu TsMakeTag('t','e','l','u') /* Telugu                            */
#define TsTag_tfng TsMakeTag('t','f','n','g') /* Tifinagh                          */
#define TsTag_tglg TsMakeTag('t','g','l','g') /* Tagalog                           */
#define TsTag_thaa TsMakeTag('t','h','a','a') /* Thaana                            */
#define TsTag_thai TsMakeTag('t','h','a','i') /* Thai                              */
#define TsTag_tibt TsMakeTag('t','i','b','t') /* Tibetan                           */
#define TsTag_tirh TsMakeTag('t','i','r','h') /* Tirhuta                           */
#define TsTag_tml2 TsMakeTag('t','m','l','2') /* Tamil v.2                         */
#define TsTag_ugar TsMakeTag('u','g','a','r') /* Ugaritic Cuneiform                */
#define TsTag_vai  TsMakeTag('v','a','i',' ') /* Vai                               */
#define TsTag_wara TsMakeTag('w','a','r','a') /* Warang_citi                       */
#define TsTag_xpeo TsMakeTag('x','p','e','o') /* Old Persian Cuneiform             */
#define TsTag_xsux TsMakeTag('x','s','u','x') /* Sumero-Akkadian Cuneiform         */
#define TsTag_yi   TsMakeTag('y','i',' ',' ') /* Yi                                */

TS_END_HEADER

#endif /* OTSCRIPT_H */
