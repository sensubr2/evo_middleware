/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Language Module									  *
*  File Name           :  Language.h		                                  *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Application Language   	  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   ramarajb  $$Date:   Apr 13 2006 14:36:50  $ *
*                                                                             *
******************************************************************************/


#ifndef _LANGUAGE_HEADER_
#define _LANGUAGE_HEADER_



/* ISO639 LANGUAGES */
#define LANGUAGE_aar		(0)
#define LANGUAGE_abk		(1)
#define LANGUAGE_ace		(2)
#define LANGUAGE_ach		(3)
#define LANGUAGE_ada		(4)
#define LANGUAGE_afa		(5)
#define LANGUAGE_afh		(6)
#define LANGUAGE_afr		(7)
#define LANGUAGE_aka		(8)
#define LANGUAGE_akk		(9)
#define LANGUAGE_alb		(10)
#define LANGUAGE_ale		(11)
#define LANGUAGE_alg		(12)
#define LANGUAGE_amh		(13)
#define LANGUAGE_ang		(14)
#define LANGUAGE_apa		(15)
#define LANGUAGE_ara		(16)
#define LANGUAGE_arc		(17)
#define LANGUAGE_arm		(18)
#define LANGUAGE_arn		(19)
#define LANGUAGE_arp		(20)
#define LANGUAGE_art		(21)
#define LANGUAGE_arw		(22)
#define LANGUAGE_asm		(23)
#define LANGUAGE_ath		(24)
#define LANGUAGE_aus		(25)
#define LANGUAGE_ava		(26)
#define LANGUAGE_ave		(27)
#define LANGUAGE_awa		(28)
#define LANGUAGE_aym		(29)
#define LANGUAGE_aze		(30)
#define LANGUAGE_bad		(31)
#define LANGUAGE_bai		(32)
#define LANGUAGE_bak		(33)
#define LANGUAGE_bal		(34)
#define LANGUAGE_bam		(35)
#define LANGUAGE_ban		(36)
#define LANGUAGE_baq		(37)
#define LANGUAGE_bas		(38)
#define LANGUAGE_bat		(39)
#define LANGUAGE_bej		(40)
#define LANGUAGE_bel		(41)
#define LANGUAGE_bem		(42)
#define LANGUAGE_ben		(43)
#define LANGUAGE_ber		(44)
#define LANGUAGE_bho		(45)
#define LANGUAGE_bih		(46)
#define LANGUAGE_bik		(47)
#define LANGUAGE_bin		(48)
#define LANGUAGE_bis		(49)
#define LANGUAGE_bla		(50)
#define LANGUAGE_bnt		(51)
#define LANGUAGE_bra		(52)
#define LANGUAGE_bre		(53)
#define LANGUAGE_btk		(54)
#define LANGUAGE_bua		(55)
#define LANGUAGE_bug		(56)
#define LANGUAGE_bul		(57)
#define LANGUAGE_bur		(58)
#define LANGUAGE_cad		(59)
#define LANGUAGE_cai		(60)
#define LANGUAGE_car		(61)
#define LANGUAGE_cat		(62)
#define LANGUAGE_cau		(63)
#define LANGUAGE_ceb		(64)
#define LANGUAGE_cel		(65)
#define LANGUAGE_cha		(66)
#define LANGUAGE_chb		(67)
#define LANGUAGE_che		(68)
#define LANGUAGE_chg		(69)
#define LANGUAGE_chi		(70)
#define LANGUAGE_chk		(71)
#define LANGUAGE_chm		(72)
#define LANGUAGE_chn		(73)
#define LANGUAGE_cho		(74)
#define LANGUAGE_chp		(75)
#define LANGUAGE_chr		(76)
#define LANGUAGE_chu		(77)
#define LANGUAGE_chv		(78)
#define LANGUAGE_chy		(79)
#define LANGUAGE_cmc		(80)
#define LANGUAGE_cop		(81)
#define LANGUAGE_cor		(82)
#define LANGUAGE_cos		(83)
#define LANGUAGE_cpe		(84)
#define LANGUAGE_cpf		(85)
#define LANGUAGE_cpp		(86)
#define LANGUAGE_cre		(87)
#define LANGUAGE_crp		(88)
#define LANGUAGE_cus		(89)
#define LANGUAGE_cze		(90)
#define LANGUAGE_dak		(91)
#define LANGUAGE_dan		(92)
#define LANGUAGE_day		(93)
#define LANGUAGE_del		(94)
#define LANGUAGE_den		(95)
#define LANGUAGE_dgr		(96)
#define LANGUAGE_din		(97)
#define LANGUAGE_div		(98)
#define LANGUAGE_doi		(99)
#define LANGUAGE_dra		(100)
#define LANGUAGE_dua		(101)
#define LANGUAGE_dum		(102)
#define LANGUAGE_dut		(103)
#define LANGUAGE_dyu		(104)
#define LANGUAGE_dzo		(105)
#define LANGUAGE_efi		(106)
#define LANGUAGE_egy		(107)
#define LANGUAGE_eka		(108)
#define LANGUAGE_elx		(109)
#define LANGUAGE_eng		(110)
#define LANGUAGE_enm		(111)
#define LANGUAGE_epo		(112)
#define LANGUAGE_est		(113)
#define LANGUAGE_ewe		(114)
#define LANGUAGE_ewo		(115)
#define LANGUAGE_fan		(116)
#define LANGUAGE_fao		(117)
#define LANGUAGE_fat		(118)
#define LANGUAGE_fij		(119)
#define LANGUAGE_fin		(120)
#define LANGUAGE_fiu		(121)
#define LANGUAGE_fon		(122)
#define LANGUAGE_fre		(123)
#define LANGUAGE_frm		(124)
#define LANGUAGE_fro		(125)
#define LANGUAGE_fry		(126)
#define LANGUAGE_ful		(127)
#define LANGUAGE_fur		(128)
#define LANGUAGE_gaa		(129)
#define LANGUAGE_gae		(130)
#define LANGUAGE_gay		(131)
#define LANGUAGE_gba		(132)
#define LANGUAGE_gem		(133)
#define LANGUAGE_geo		(134)
#define LANGUAGE_ger		(135)
#define LANGUAGE_gez		(136)
#define LANGUAGE_gil		(137)
#define LANGUAGE_glg		(138)
#define LANGUAGE_gmh		(139)
#define LANGUAGE_goh		(140)
#define LANGUAGE_gon		(141)
#define LANGUAGE_gor		(142)
#define LANGUAGE_got		(143)
#define LANGUAGE_grb		(144)
#define LANGUAGE_grc		(145)
#define LANGUAGE_gre		(146)
#define LANGUAGE_grn		(147)
#define LANGUAGE_guj		(148)
#define LANGUAGE_gwi		(149)
#define LANGUAGE_hai		(150)
#define LANGUAGE_hau		(151)
#define LANGUAGE_haw		(152)
#define LANGUAGE_heb		(153)
#define LANGUAGE_her		(154)
#define LANGUAGE_hil		(155)
#define LANGUAGE_him		(156)
#define LANGUAGE_hin		(157)
#define LANGUAGE_hit		(158)
#define LANGUAGE_hmn		(159)
#define LANGUAGE_hmo		(160)
#define LANGUAGE_hun		(161)
#define LANGUAGE_hup		(162)
#define LANGUAGE_iba		(163)
#define LANGUAGE_ibo		(164)
#define LANGUAGE_ice		(165)
#define LANGUAGE_ijo		(166)
#define LANGUAGE_iku		(167)
#define LANGUAGE_ile		(168)
#define LANGUAGE_ilo		(169)
#define LANGUAGE_ina		(170)
#define LANGUAGE_inc		(171)
#define LANGUAGE_ind		(172)
#define LANGUAGE_ine		(173)
#define LANGUAGE_ipk		(174)
#define LANGUAGE_ira		(175)
#define LANGUAGE_iri		(176)
#define LANGUAGE_iro		(177)
#define LANGUAGE_ita		(178)
#define LANGUAGE_jav		(179)
#define LANGUAGE_jpn		(180)
#define LANGUAGE_jpr		(181)
#define LANGUAGE_jrb		(182)
#define LANGUAGE_kaa		(183)
#define LANGUAGE_kab		(184)
#define LANGUAGE_kac		(185)
#define LANGUAGE_kal		(186)
#define LANGUAGE_kam		(187)
#define LANGUAGE_kan		(188)
#define LANGUAGE_kar		(189)
#define LANGUAGE_kas		(190)
#define LANGUAGE_kau		(191)
#define LANGUAGE_kaw		(192)
#define LANGUAGE_kaz		(193)
#define LANGUAGE_kha		(194)
#define LANGUAGE_khi		(195)
#define LANGUAGE_khm		(196)
#define LANGUAGE_kho		(197)
#define LANGUAGE_kik		(198)
#define LANGUAGE_kin		(199)
#define LANGUAGE_kir		(200)
#define LANGUAGE_kli		(201)
#define LANGUAGE_kmb		(202)
#define LANGUAGE_kok		(203)
#define LANGUAGE_kom		(204)
#define LANGUAGE_kon		(205)
#define LANGUAGE_kor		(206)
#define LANGUAGE_kos		(207)
#define LANGUAGE_kpe		(208)
#define LANGUAGE_kro		(209)
#define LANGUAGE_kru		(210)
#define LANGUAGE_kua		(211)
#define LANGUAGE_kum		(212)
#define LANGUAGE_kur		(213)
#define LANGUAGE_kut		(214)
#define LANGUAGE_lad		(215)
#define LANGUAGE_lah		(216)
#define LANGUAGE_lam		(217)
#define LANGUAGE_lao		(218)
#define LANGUAGE_lat		(219)
#define LANGUAGE_lav		(220)
#define LANGUAGE_lez		(221)
#define LANGUAGE_lin		(222)
#define LANGUAGE_lit		(223)
#define LANGUAGE_lol		(224)
#define LANGUAGE_loz		(225)
#define LANGUAGE_ltz		(226)
#define LANGUAGE_lua		(227)
#define LANGUAGE_lub		(228)
#define LANGUAGE_lug		(229)
#define LANGUAGE_lui		(230)
#define LANGUAGE_lun		(231)
#define LANGUAGE_luo		(232)
#define LANGUAGE_lus		(233)
#define LANGUAGE_mac		(234)
#define LANGUAGE_mad		(235)
#define LANGUAGE_mag		(236)
#define LANGUAGE_mah		(237)
#define LANGUAGE_mai		(238)
#define LANGUAGE_mak		(239)
#define LANGUAGE_mal		(240)
#define LANGUAGE_man		(241)
#define LANGUAGE_mao		(242)
#define LANGUAGE_map		(243)
#define LANGUAGE_mar		(244)
#define LANGUAGE_mas		(245)
#define LANGUAGE_max		(246)
#define LANGUAGE_may		(247)
#define LANGUAGE_mdr		(248)
#define LANGUAGE_men		(249)
#define LANGUAGE_mga		(250)
#define LANGUAGE_mic		(251)
#define LANGUAGE_min		(252)
#define LANGUAGE_mis		(253)
#define LANGUAGE_mkh		(254)
#define LANGUAGE_mlg		(255)
#define LANGUAGE_mlt		(256)
#define LANGUAGE_mni		(257)
#define LANGUAGE_mno		(258)
#define LANGUAGE_moh		(259)
#define LANGUAGE_mol		(260)
#define LANGUAGE_mon		(261)
#define LANGUAGE_mos		(262)
#define LANGUAGE_mul		(263)
#define LANGUAGE_mun		(264)
#define LANGUAGE_mus		(265)
#define LANGUAGE_mwr		(266)
#define LANGUAGE_myn		(267)
#define LANGUAGE_nah		(268)
#define LANGUAGE_nai		(269)
#define LANGUAGE_nau		(270)
#define LANGUAGE_nav		(271)
#define LANGUAGE_nbl		(272)
#define LANGUAGE_nde		(273)
#define LANGUAGE_ndo		(274)
#define LANGUAGE_nep		(275)
#define LANGUAGE_new		(276)
#define LANGUAGE_nia		(277)
#define LANGUAGE_nic		(278)
#define LANGUAGE_niu		(279)
#define LANGUAGE_non		(280)
#define LANGUAGE_nor		(281)
#define LANGUAGE_nso		(282)
#define LANGUAGE_nub		(283)
#define LANGUAGE_nya		(284)
#define LANGUAGE_nym		(285)
#define LANGUAGE_nyn		(286)
#define LANGUAGE_nyo		(287)
#define LANGUAGE_nzi		(288)
#define LANGUAGE_oci		(289)
#define LANGUAGE_oji		(290)
#define LANGUAGE_ori		(291)
#define LANGUAGE_orm		(292)
#define LANGUAGE_osa		(293)
#define LANGUAGE_oss		(294)
#define LANGUAGE_ota		(295)
#define LANGUAGE_oto		(296)
#define LANGUAGE_paa		(297)
#define LANGUAGE_pag		(298)
#define LANGUAGE_pal		(299)
#define LANGUAGE_pam		(300)
#define LANGUAGE_pan		(301)
#define LANGUAGE_pap		(302)
#define LANGUAGE_pau		(303)
#define LANGUAGE_peo		(304)
#define LANGUAGE_per		(305)
#define LANGUAGE_phi		(306)
#define LANGUAGE_phn		(307)
#define LANGUAGE_pli		(308)
#define LANGUAGE_pol		(309)
#define LANGUAGE_pon		(310)
#define LANGUAGE_por		(311)
#define LANGUAGE_pra		(312)
#define LANGUAGE_pro		(313)
#define LANGUAGE_pus		(314)
#define LANGUAGE_que		(315)
#define LANGUAGE_raj		(316)
#define LANGUAGE_rap		(317)
#define LANGUAGE_rar		(318)
#define LANGUAGE_roa		(319)
#define LANGUAGE_roh		(320)
#define LANGUAGE_rom		(321)
#define LANGUAGE_rum		(322)
#define LANGUAGE_run		(323)
#define LANGUAGE_rus		(324)
#define LANGUAGE_sad		(325)
#define LANGUAGE_sag		(326)
#define LANGUAGE_sah		(327)
#define LANGUAGE_sai		(328)
#define LANGUAGE_sal		(329)
#define LANGUAGE_sam		(330)
#define LANGUAGE_san		(331)
#define LANGUAGE_sas		(332)
#define LANGUAGE_sat		(333)
#define LANGUAGE_scc		(334)
#define LANGUAGE_sco		(335)
#define LANGUAGE_scr		(336)
#define LANGUAGE_sel		(337)
#define LANGUAGE_sem		(338)
#define LANGUAGE_sga		(339)
#define LANGUAGE_shn		(340)
#define LANGUAGE_sid		(341)
#define LANGUAGE_sin		(342)
#define LANGUAGE_sio		(343)
#define LANGUAGE_sit		(344)
#define LANGUAGE_sla		(345)
#define LANGUAGE_slo		(346)
#define LANGUAGE_slv		(347)
#define LANGUAGE_smi		(348)
#define LANGUAGE_smo		(349)
#define LANGUAGE_sna		(350)
#define LANGUAGE_snd		(351)
#define LANGUAGE_snk		(352)
#define LANGUAGE_sog		(353)
#define LANGUAGE_som		(354)
#define LANGUAGE_son		(355)
#define LANGUAGE_sot		(356)
#define LANGUAGE_spa		(357)
#define LANGUAGE_srd		(358)
#define LANGUAGE_srr		(359)
#define LANGUAGE_ssa		(360)
#define LANGUAGE_ssw		(361)
#define LANGUAGE_suk		(362)
#define LANGUAGE_sun		(363)
#define LANGUAGE_sus		(364)
#define LANGUAGE_sux		(365)
#define LANGUAGE_swa		(366)
#define LANGUAGE_swe		(367)
#define LANGUAGE_syr		(368)
#define LANGUAGE_tah		(369)
#define LANGUAGE_tai		(370)
#define LANGUAGE_tam		(371)
#define LANGUAGE_tat		(372)
#define LANGUAGE_tel		(373)
#define LANGUAGE_tem		(374)
#define LANGUAGE_ter		(375)
#define LANGUAGE_tet		(376)
#define LANGUAGE_tgk		(377)
#define LANGUAGE_tgl		(378)
#define LANGUAGE_tha		(379)
#define LANGUAGE_tib		(380)
#define LANGUAGE_tig		(381)
#define LANGUAGE_tir		(382)
#define LANGUAGE_tiv		(383)
#define LANGUAGE_tkl		(384)
#define LANGUAGE_tli		(385)
#define LANGUAGE_tmh		(386)
#define LANGUAGE_tog		(387)
#define LANGUAGE_ton		(388)
#define LANGUAGE_tpi		(389)
#define LANGUAGE_tsi		(390)
#define LANGUAGE_tsn		(391)
#define LANGUAGE_tso		(392)
#define LANGUAGE_tuk		(393)
#define LANGUAGE_tum		(394)
#define LANGUAGE_tur		(395)
#define LANGUAGE_tut		(396)
#define LANGUAGE_tvl		(397)
#define LANGUAGE_twi		(398)
#define LANGUAGE_tyv		(399)
#define LANGUAGE_uga		(400)
#define LANGUAGE_uig		(401)
#define LANGUAGE_ukr		(402)
#define LANGUAGE_umb		(403)
#define LANGUAGE_und		(404)
#define LANGUAGE_urd		(405)
#define LANGUAGE_uzb		(406)
#define LANGUAGE_vai		(407)
#define LANGUAGE_ven		(408)
#define LANGUAGE_vie		(409)
#define LANGUAGE_vol		(410)
#define LANGUAGE_vot		(411)
#define LANGUAGE_wak		(412)
#define LANGUAGE_wal		(413)
#define LANGUAGE_war		(414)
#define LANGUAGE_was		(415)
#define LANGUAGE_wel		(416)
#define LANGUAGE_wen		(417)
#define LANGUAGE_wol		(418)
#define LANGUAGE_xho		(419)
#define LANGUAGE_yao		(420)
#define LANGUAGE_yap		(421)
#define LANGUAGE_yid		(422)
#define LANGUAGE_yor		(423)
#define LANGUAGE_ypk		(424)
#define LANGUAGE_zap		(425)
#define LANGUAGE_zen		(426)
#define LANGUAGE_zha		(427)
#define LANGUAGE_znd		(428)
#define LANGUAGE_zul		(429)
#define LANGUAGE_zun		(430)

#define TXT_NULL                            0
#define TXT_GUIDE_TITLE                     1
#define TXT_TITLE_TUNERCONTROL              2
#define TXT_HELP_TUNERCONTROL               3
#define TXT_PROMPT_TUNE_FREQ                4
#define TXT_PROMPT_TUNE_POLARISATION        5
#define TXT_PROMPT_TUNE_SYMBOLRATE          6
#define TXT_PROMPT_TUNE_INNER_FECRATE       7
#define TXT_PROMPT_TUNE_TUNERSTATUS         8
#define TXT_PROMPT_TUNE_SIGNALLEVEL         9
#define TXT_VALUE_TUNE_HORIZONTAL           10
#define TXT_VALUE_TUNE_VERTICAL             11
#define TXT_VALUE_TUNE_FEC_1_2              12
#define TXT_VALUE_TUNE_FEC_2_3              13
#define TXT_VALUE_TUNE_FEC_3_4              14
#define TXT_VALUE_TUNE_FEC_5_6              15
#define TXT_VALUE_TUNE_FEC_7_8              16
#define TXT_VALUE_TUNE_FEC_NONE             17
#define TXT_PROMPT_TUNE_MODULATION          18
#define TXT_VALUE_TUNE_BPSK                 19
#define TXT_VALUE_TUNE_QPSK                 20
#define TXT_HELP_ENTERVALUE                 21
#define TXT_HELP_USELEFTRIGHT               22
#define TXT_HELP_PRESSBACKTORETURN          23
#define TXT_VALUE_NA                        24
#define TXT_VALUE_SERVICE_STARTINGUP        25
#define TXT_VALUE_SERVICE_AWAITINGLOCK      26
#define TXT_VALUE_SERVICE_NOSIGNALLOCK      27
#define TXT_VALUE_SERVICE_NOSERVSEL         28
#define TXT_VALUE_SERVICE_AWAITINGINFO      29
#define TXT_VALUE_SERVICE_SERVUNAVAIL       30
#define TXT_VALUE_SERVICE_RUNNING           31
#define TXT_PROMPT_TUNE_LOFREQ              32 
#define TXT_PROMPT_TUNE_IFSPECTRUM          33
#define TXT_VALUE_TUNE_INVERT               34
#define TXT_VALUE_TUNE_NORMAL               35
#define TXT_PROMPT_PREVPAGE                 36
#define TXT_PROMPT_NEXTPAGE                 37
#define TXT_HELP_SERVICEGUIDE               38
#define TXT_MESSAGE_ERROR_RETURN            39
#define TXT_SIM_HTML_WELCOME_TEXT           40
#define TXT_BRSIM_INFO_TEXT_FORMAT          41
#define TXT_BRSIM_LOAD_TEXT                 42
#define TXT_BRSIM_TV_TEXT                   43
#define TXT_BRSIM_CHANGE_OSD_LANG			44
#define TXT_VALUE_TUNE_QAM16                45
#define TXT_VALUE_TUNE_QAM32                46
#define TXT_VALUE_TUNE_QAM64                47
#define TXT_VALUE_TUNE_QAM128               48
#define TXT_VALUE_TUNE_QAM256               49
#define TXT_TITLE_RCVSETUP                  50
#define TXT_HELP_RCVSETUP                   51
#define TXT_PROMPT_RCVSETUP_TVSCART         52
#define TXT_PROMPT_RCVSETUP_VIDEOSCART      53
#define TXT_VALUE_RCVSETUP_V_COMPOSITE_AND_RGB  54
#define TXT_VALUE_RCVSETUP_V_COMPOSITE_ONLY     55
#define TXT_VALUE_RCVSETUP_V_COMPOSITE_AND_Y_C  56
#define TXT_VALUE_RCVSETUP_V_Y_C            57
#define TXT_PROMPT_RCVSETUP_PROXYIP         58
#define TXT_PROMPT_RCVSETUP_PROXY_PORT		59
#define TXT_PROMPT_RCVSETUP_PROXY_SECPORT	60
#define TXT_PROMPT_RCVSETUP_SERVERIP        61
#define TXT_PROMPT_RCVSETUP_SERVER_PORT		62
#define TXT_PROMPT_RCVSETUP_DEFLINESTD      63
#define TXT_VALUE_RCVSETUP_DLS_625_LINE     64
#define TXT_VALUE_RCVSETUP_DLS_525_LINE     65
#define TXT_SERVICE_ID                      66
#define TXT_SIM_CORE_WELCOME_TEXT           67
#define TXT_PROMPT_RCVSETUP_BOUQUET			68
#define TXT_PROMPT_RCVSETUP_BOUQUET_HEX		69
#define TXT_BROWSER_VERSION_FORMAT          70
#define TXT_JVM_VERSION_FORMAT              71
#define TXT_IENGINE_VERSION_FORMAT          72
#define TXT_PROMPT_SERVICE_LISTING          73
#define TXT_SERVICE_LISTING_BAT             74
#define TXT_SERVICE_LISTING_NIT             75

/* Languages */
#define NUM_OSD_LANGUAGES_SUPPORTED (1)
#define NUM_AUDIO_LANGUAGES_SUPPORTED (431)

extern const USHORT g_usSupportedLanguages[NUM_OSD_LANGUAGES_SUPPORTED];

extern const UBYTE * GetEngineErrorText(USHORT text_id);

#define BOOL BOOLEAN

typedef unsigned char G_BYTE;
typedef unsigned short WORD;
typedef unsigned short WCHAR;



void CBiDiLayout(WCHAR * lpsLogBuf, int nLogBufLen,
	BOOL bRTL, WCHAR *lpszVisBuf, int nVisBufMaxLen, int *pnVisBufLen);

void CShapeBuffer(char * lpsLogBuf, int nLogBufLen,
	WCHAR *lpszShapedBuf, int nShapedBufMaxLen, int *pnShapedBufLen);

const UBYTE * BootJavaGetErrorText(USHORT text_id);

STATUS SetDefaultLanguageTable(void);

#endif /* #ifndef _LANGUAGE_HEADER_ */
