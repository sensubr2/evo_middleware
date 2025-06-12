/*
* Copyright (c) 2014: Cisco Systems Limited
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any
* other associated intellectual property rights are vested in NDS Limited and
* may not be used except in accordance with the terms of the licence that you
* have entered into with NDS Limited. Use of this material without an express
* licence from NDS Limited shall be an infringement of copyright and any other
* intellectual property rights that may be incorporated with this material.
*
* $Id: $
*/

#include "DownloadDelivererTest.h"
#include "Segment.h"

namespace abr {

namespace network_tests {


#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT


static const porting::string SERIALIZED_MAIN_MANIFEST = porting::string(
            "#EXTM3U\n"
            "#EXT-X-SOURCE:\"http://unittest/movies/XXX/master.m3u8\"\n"
            "#EXT-X-STREAM-INF:BANDWIDTH=3000000,RESOLUTION=1280x1280\n"
            "variant.m3u8\n");

static const porting::string SERIALIZED_PLAYLIST_1= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "3000/1.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/2.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/3.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/4.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/5.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/6.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/7.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/8.ts\"\n");
static const porting::string SERIALIZED_PLAYLIST_2= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "3000/1.ts\n"
            "#EXTINF:10,\n"
            "3000/2.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/3.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/4.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/5.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/6.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/7.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/8.ts\"\n");
static const porting::string SERIALIZED_PLAYLIST_3= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "3000/1.ts\n"
            "#EXTINF:10,\n"
            "3000/2.ts\n"
            "#EXTINF:10,\n"
            "3000/3.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/4.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/5.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/6.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/7.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/8.ts\"\n");
static const porting::string SERIALIZED_PLAYLIST_4= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "3000/1.ts\n"
            "#EXTINF:10,\n"
            "3000/2.ts\n"
            "#EXTINF:10,\n"
            "3000/3.ts\n"
            "#EXTINF:10,\n"
            "3000/4.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/5.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/6.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/7.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/8.ts\"\n");
static const porting::string SERIALIZED_PLAYLIST_5= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "3000/1.ts\n"
            "#EXTINF:10,\n"
            "3000/2.ts\n"
            "#EXTINF:10,\n"
            "3000/3.ts\n"
            "#EXTINF:10,\n"
            "3000/4.ts\n"
            "#EXTINF:10,\n"
            "3000/5.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/6.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/7.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/8.ts\"\n");
static const porting::string SERIALIZED_PLAYLIST_6= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "3000/1.ts\n"
            "#EXTINF:10,\n"
            "3000/2.ts\n"
            "#EXTINF:10,\n"
            "3000/3.ts\n"
            "#EXTINF:10,\n"
            "3000/4.ts\n"
            "#EXTINF:10,\n"
            "3000/5.ts\n"
            "#EXTINF:10,\n"
            "3000/6.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/7.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/8.ts\"\n");
static const porting::string SERIALIZED_PLAYLIST_7= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "3000/1.ts\n"
            "#EXTINF:10,\n"
            "3000/2.ts\n"
            "#EXTINF:10,\n"
            "3000/3.ts\n"
            "#EXTINF:10,\n"
            "3000/4.ts\n"
            "#EXTINF:10,\n"
            "3000/5.ts\n"
            "#EXTINF:10,\n"
            "3000/6.ts\n"
            "#EXTINF:10,\n"
            "3000/7.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/8.ts\"\n");
static const porting::string SERIALIZED_PLAYLIST_8= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXTINF:10,\n"
            "3000/1.ts\n"
            "#EXTINF:10,\n"
            "3000/2.ts\n"
            "#EXTINF:10,\n"
            "3000/3.ts\n"
            "#EXTINF:10,\n"
            "3000/4.ts\n"
            "#EXTINF:10,\n"
            "3000/5.ts\n"
            "#EXTINF:10,\n"
            "3000/6.ts\n"
            "#EXTINF:10,\n"
            "3000/7.ts\n"
            "#EXTINF:10,\n"
            "3000/8.ts\n"
            "#EXT-X-ENDLIST\n");


/*********************************************************************************/

static const porting::string SERIALIZED_PLAYLIST_HOST_URLS_1= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/1.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/2.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/3.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/4.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/5.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/6.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/7.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/8.ts\"\n");
static const porting::string SERIALIZED_PLAYLIST_HOST_URLS_2= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/1.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/2.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/3.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/4.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/5.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/6.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/7.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/8.ts\"\n");
static const porting::string SERIALIZED_PLAYLIST_HOST_URLS_3= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/1.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/2.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/3.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/4.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/5.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/6.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/7.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/8.ts\"\n");
static const porting::string SERIALIZED_PLAYLIST_HOST_URLS_4= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/1.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/2.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/3.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/4.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/5.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/6.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/7.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/8.ts\"\n");
static const porting::string SERIALIZED_PLAYLIST_HOST_URLS_5= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/1.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/2.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/3.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/4.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/5.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/6.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/7.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/8.ts\"\n");
static const porting::string SERIALIZED_PLAYLIST_HOST_URLS_6= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/1.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/2.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/3.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/4.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/5.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/6.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/7.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/8.ts\"\n");
static const porting::string SERIALIZED_PLAYLIST_HOST_URLS_7= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/1.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/2.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/3.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/4.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/5.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/6.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/7.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/8.ts\"\n");
static const porting::string SERIALIZED_PLAYLIST_HOST_URLS_8= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/1.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/2.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/3.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/4.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/5.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/6.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/7.ts\n"
            "#EXTINF:10,\n"
            "/home/downloads/movies/XXX/8.ts\n"
            "#EXT-X-ENDLIST\n");

/*********************************************************************************************/


static const porting::string SERIALIZED_PLAYLIST_WITH_BYTERANGE_1= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "3000/_1_movie_part1.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part1.ts\",BYTERANGE=\"3750000@3750000\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part1.ts\",BYTERANGE=\"3750000@7500000\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part1.ts\",BYTERANGE=\"3750000@11250000\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@0\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@3750000\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@7500000\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@11250000\"\n");
static const porting::string SERIALIZED_PLAYLIST_WITH_BYTERANGE_2= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "3000/_1_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_2_movie_part1.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part1.ts\",BYTERANGE=\"3750000@7500000\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part1.ts\",BYTERANGE=\"3750000@11250000\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@0\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@3750000\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@7500000\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@11250000\"\n");
static const porting::string SERIALIZED_PLAYLIST_WITH_BYTERANGE_3= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "3000/_1_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_2_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_3_movie_part1.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part1.ts\",BYTERANGE=\"3750000@11250000\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@0\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@3750000\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@7500000\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@11250000\"\n");
static const porting::string SERIALIZED_PLAYLIST_WITH_BYTERANGE_4= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "3000/_1_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_2_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_3_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_4_movie_part1.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@0\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@3750000\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@7500000\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@11250000\"\n");
static const porting::string SERIALIZED_PLAYLIST_WITH_BYTERANGE_5= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "3000/_1_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_2_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_3_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_4_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_5_movie_part2.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@3750000\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@7500000\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@11250000\"\n");
static const porting::string SERIALIZED_PLAYLIST_WITH_BYTERANGE_6= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "3000/_1_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_2_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_3_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_4_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_5_movie_part2.ts\n"
            "#EXTINF:10,\n"
            "3000/_6_movie_part2.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@7500000\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@11250000\"\n");
static const porting::string SERIALIZED_PLAYLIST_WITH_BYTERANGE_7= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "3000/_1_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_2_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_3_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_4_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_5_movie_part2.ts\n"
            "#EXTINF:10,\n"
            "3000/_6_movie_part2.ts\n"
            "#EXTINF:10,\n"
            "3000/_7_movie_part2.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=\"3750000@11250000\"\n");
static const porting::string SERIALIZED_PLAYLIST_WITH_BYTERANGE_8= porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXTINF:10,\n"
            "3000/_1_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_2_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_3_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_4_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_5_movie_part2.ts\n"
            "#EXTINF:10,\n"
            "3000/_6_movie_part2.ts\n"
            "#EXTINF:10,\n"
            "3000/_7_movie_part2.ts\n"
            "#EXTINF:10,\n"
            "3000/_8_movie_part2.ts\n"
            "#EXT-X-ENDLIST\n");


struct FullManifestInfo {
    porting::string m3u8file;
    porting::string  url;

};


DownloadDelivererPreprocesor::DownloadDelivererPreprocesor(abr::DelivererCallback &callback, abr::StreamStatistics &statistics,abr::DeliveryMode &deliveryMode):
    TrivialPreprocessor(callback, statistics,deliveryMode) {
}

void DownloadDelivererPreprocesor::acceptChunk(abr::porting::shared_ptr<abr::Chunk> chunk) {
    TrivialPreprocessor::acceptChunk(chunk);
    if(!chunk->isSendInfoType() && !chunk->isFlushTrigger() && chunk->getChunkType() != abr::Chunk::ABANDON_CURRENT_SEGMENT) {
        if (chunk->getChunkType() == abr::Chunk::SEGMENT_AUDIO || chunk->getChunkType() == abr::Chunk::SEGMENT_SUBTITLE){
            m_segmenter->generateSegments(*chunk);
        } else {
            chunk->split();
        }
        DownloadImpl::receiveOneChunk(chunk);
        m_previousChunk = chunk;
    }
}

void DownloadDelivererPreprocesor::doDeliverStreamingReady(const deliverer::paced::UnsegmentedChunk::LIST &s, const deliverer::paced::UnsegmentedChunk::LIST::iterator &i,
                             const bool followingFlush, const bool followingEcmPsiChange) {
}

bool DownloadDelivererPreprocesor::doIsReadyToDeliverSegment(const deliverer::paced::UnsegmentedChunk::LIST::iterator &s) {
    return true;
}

void DownloadDelivererPreprocesor::doReceiveOneChunk(porting::shared_ptr<Chunk> &chunk) {
    Chunk::ChunkType type = chunk->getChunkType();
    switch (type ){
    case abr::Chunk::SEGMENT_AUDIO:
        m_segmenter->ingestSegments(chunk,m_previousAudioChunk,m_list);
        break;
    case abr::Chunk::SEGMENT_SUBTITLE:
        m_segmenter->ingestSegments(chunk,m_previousSubtitleChunk,m_list);
        break;
    default:
         m_segmenter->ingestSegments(chunk,m_previousChunk,m_list);
    }
    for (deliverer::paced::UnsegmentedChunk::LIST::iterator it = m_list.begin();it != m_list.end();++it ) {
        if (it->type == deliverer::paced::Segment::NORMAL) {
            if (DownloadImpl::isReadyToDeliverSegment(it)) {
                DownloadImpl::deliverSegment(*it);
            }
        }
    }
    m_list.clear();
}

deliverer::paced::UnsegmentedChunk::LIST& DownloadDelivererPreprocesor::getSegmentsList() {
    return m_list;
}



TEST_F(DownloadDelivererTest, downloadAssetFreshSession) {
    using namespace abr::mocks;

    ABR_SEGMENT_INFO segmentInfo [8] = {
        {"3000/1.ts",1,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/2.ts",2,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/3.ts",3,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/4.ts",4,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/5.ts",5,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/6.ts",6,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/7.ts",7,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/8.ts",8,ABR_PERSIST_SEGMENT_COMPLETE}
    };
    ABR_DOWNLOAD_PROGRESS downloadProgress[8] = {
        {8,1,80000,10000,0},
        {8,2,80000,20000,0},
        {8,3,80000,30000,0},
        {8,4,80000,40000,0},
        {8,5,80000,50000,0},
        {8,6,80000,60000,0},
        {8,7,80000,70000,0},
        {8,8,80000,80000,0},
    };

    FullManifestInfo expected_manifest[9] = {
      {SERIALIZED_MAIN_MANIFEST,porting::string("http://unittest/movies/XXX/master.m3u8")},
      {SERIALIZED_PLAYLIST_1,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_2,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_3,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_4,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_5,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_6,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_7,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_8,   porting::string("http://unittest/movies/XXX/variant.m3u8")}
    };

    struct PersistFullSegmentObserver: IPersistFullSegmentObserver {
        PersistFullSegmentObserver(ABR_SEGMENT_INFO* segment_info,ABR_DOWNLOAD_PROGRESS* download_progress):
            m_exepctedSegmentInfo(segment_info),m_exepctedDownloadProgress(download_progress),m_currentIndex(0) {

        }

    public:
        virtual ABR_PERSIST_FULL_SEGMENT_RETURNS persistFullSegment(const unsigned char *data, const unsigned long dataLength,
                                                                     const ABR_CHUNK_INFO *chunkInfo, ABR_SEGMENT_INFO *
                                                                    segmentInfo, ABR_DOWNLOAD_PROGRESS *downloadProgress) {
            if (m_currentIndex < 8) {
                checkSegmentInfo (&m_exepctedSegmentInfo[m_currentIndex],segmentInfo);
                checkDownloadProgress(&m_exepctedDownloadProgress[m_currentIndex],downloadProgress);
            } else {
                GTEST_NONFATAL_FAILURE_("Faliure: not expected more that 8 calls.");
            }
            ++m_currentIndex;
            return ABR_PERSIST_FULL_SEGMENT_SUCCESS;
        }
        void checkSegmentInfo(ABR_SEGMENT_INFO * expected, ABR_SEGMENT_INFO *received) {
            EXPECT_EQ(expected->_segmentIndex,received->_segmentIndex);
            EXPECT_EQ(expected->_segmentType,received->_segmentType);
            EXPECT_STREQ(expected->_segmentURL,received->_segmentURL);

        }

        void checkDownloadProgress(ABR_DOWNLOAD_PROGRESS* expected,ABR_DOWNLOAD_PROGRESS* received) {
            EXPECT_EQ(expected->_totalObjectsCount,received->_totalObjectsCount);
            EXPECT_EQ(expected->_acquiredObjectsCount,received->_acquiredObjectsCount);
            EXPECT_EQ(expected->_totalDurationMs,received->_totalDurationMs);
            EXPECT_EQ(expected->_acquiredDurationMs,received->_acquiredDurationMs);
        }

        ABR_SEGMENT_INFO* m_exepctedSegmentInfo;
        ABR_DOWNLOAD_PROGRESS* m_exepctedDownloadProgress;
        int m_currentIndex;
    };

    struct PersistFullManifestObserver: public  IPersistFullManifestObserver{
    public:

        PersistFullManifestObserver(FullManifestInfo* expected_full_manifest_info):
            m_expectedFullManifestInfo(expected_full_manifest_info), m_currentIndex(0) {

        }

        virtual ABR_PERSIST_FULL_MANIFEST_RETURNS persistFullManifest(const char *data, const int length, const char *manifestUrl) {
            FullManifestInfo received = {
                data,manifestUrl
            };
            if (m_currentIndex < 9) {
                checkFullManiestnfo(&m_expectedFullManifestInfo[m_currentIndex],&received);
            } else {
                GTEST_NONFATAL_FAILURE_("Faliure: not expected more that 9 calls.");
            }
            ++m_currentIndex;
            return ABR_PERSIST_FULL_MANIFEST_SUCCESS;
        }
        void checkFullManiestnfo (FullManifestInfo* expected, FullManifestInfo* received) {
            EXPECT_EQ(expected->m3u8file,received->m3u8file);
            EXPECT_EQ(expected->url,received->url);
        }

        FullManifestInfo* m_expectedFullManifestInfo;
        int m_currentIndex;
    };

    m_thisHandler.m_PersistFullSegmentObserver.reset(static_cast<IPersistFullSegmentObserver*>(new PersistFullSegmentObserver(segmentInfo,downloadProgress)));
    m_thisHandler.m_PersistFullManifestObserver.reset(static_cast<IPersistFullManifestObserver*>(new PersistFullManifestObserver(expected_manifest)));



    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/movies/XXX/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/movies/XXX/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "3000/1.ts\n"
            "#EXTINF:10,\n"
            "3000/2.ts\n"
            "#EXTINF:10,\n"
            "3000/3.ts\n"
            "#EXTINF:10,\n"
            "3000/4.ts\n"
            "#EXTINF:10,\n"
            "3000/5.ts\n"
            "#EXTINF:10,\n"
            "3000/6.ts\n"
            "#EXTINF:10,\n"
            "3000/7.ts\n"
            "#EXTINF:10,\n"
            "3000/8.ts\n"
            "#EXT-X-ENDLIST\n" <<
        DownloadRate(100000000) <<
        ExpectationDetail(DownloadInitialiser) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/1.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DelivererBurstPoint(1000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/2.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/3.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/4.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/5.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/6.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/7.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/8.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/movies/XXX/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());

}





TEST_F(DownloadDelivererTest, downloadAssetFreshSessionHostChangingUris) {
    using namespace abr::mocks;

    ABR_SEGMENT_INFO segmentInfo [8] = {
        {"3000/1.ts",1,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/2.ts",2,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/3.ts",3,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/4.ts",4,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/5.ts",5,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/6.ts",6,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/7.ts",7,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/8.ts",8,ABR_PERSIST_SEGMENT_COMPLETE}
    };

    const char* hostUris[8] = {
        "/home/downloads/movies/XXX/1.ts",
        "/home/downloads/movies/XXX/2.ts",
        "/home/downloads/movies/XXX/3.ts",
        "/home/downloads/movies/XXX/4.ts",
        "/home/downloads/movies/XXX/5.ts",
        "/home/downloads/movies/XXX/6.ts",
        "/home/downloads/movies/XXX/7.ts",
        "/home/downloads/movies/XXX/8.ts",
    };

    ABR_DOWNLOAD_PROGRESS downloadProgress[8] = {
        {8,1,80000,10000,0},
        {8,2,80000,20000,0},
        {8,3,80000,30000,0},
        {8,4,80000,40000,0},
        {8,5,80000,50000,0},
        {8,6,80000,60000,0},
        {8,7,80000,70000,0},
        {8,8,80000,80000,0},
    };

    FullManifestInfo expected_manifest[9] = {
      {SERIALIZED_MAIN_MANIFEST,porting::string("http://unittest/movies/XXX/master.m3u8")},
      {SERIALIZED_PLAYLIST_HOST_URLS_1,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_HOST_URLS_2,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_HOST_URLS_3,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_HOST_URLS_4,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_HOST_URLS_5,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_HOST_URLS_6,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_HOST_URLS_7,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_HOST_URLS_8,   porting::string("http://unittest/movies/XXX/variant.m3u8")}
    };

    struct PersistFullSegmentObserver: IPersistFullSegmentObserver {
        PersistFullSegmentObserver(ABR_SEGMENT_INFO* segment_info,ABR_DOWNLOAD_PROGRESS* download_progress,const char** host_urls):
            m_exepctedSegmentInfo(segment_info),m_exepctedDownloadProgress(download_progress),m_currentIndex(0),m_hostUrls(host_urls) {

        }

    public:
        virtual ABR_PERSIST_FULL_SEGMENT_RETURNS persistFullSegment(const unsigned char *data, const unsigned long dataLength,
                                                                     const ABR_CHUNK_INFO *chunkInfo, ABR_SEGMENT_INFO *
                                                                    segmentInfo, ABR_DOWNLOAD_PROGRESS *downloadProgress) {
            if (m_currentIndex < 8) {
                checkSegmentInfo (&m_exepctedSegmentInfo[m_currentIndex],segmentInfo);
                strcpy(segmentInfo->_segmentURL,m_hostUrls[m_currentIndex]);
                checkDownloadProgress(&m_exepctedDownloadProgress[m_currentIndex],downloadProgress);
            } else {
                GTEST_NONFATAL_FAILURE_("Faliure: not expected more that 8 calls.");
            }
            ++m_currentIndex;
            return ABR_PERSIST_FULL_SEGMENT_SUCCESS;
        }
        void checkSegmentInfo(ABR_SEGMENT_INFO * expected, ABR_SEGMENT_INFO *received) {
            EXPECT_EQ(expected->_segmentIndex,received->_segmentIndex);
            EXPECT_EQ(expected->_segmentType,received->_segmentType);
            EXPECT_STREQ(expected->_segmentURL,received->_segmentURL);
        }

        void checkDownloadProgress(ABR_DOWNLOAD_PROGRESS* expected,ABR_DOWNLOAD_PROGRESS* received) {
            EXPECT_EQ(expected->_totalObjectsCount,received->_totalObjectsCount);
            EXPECT_EQ(expected->_acquiredObjectsCount,received->_acquiredObjectsCount);
            EXPECT_EQ(expected->_totalDurationMs,received->_totalDurationMs);
            EXPECT_EQ(expected->_acquiredDurationMs,received->_acquiredDurationMs);
        }

        ABR_SEGMENT_INFO* m_exepctedSegmentInfo;
        ABR_DOWNLOAD_PROGRESS* m_exepctedDownloadProgress;
        int m_currentIndex;
        const char** m_hostUrls;
    };

    struct PersistFullManifestObserver: public  IPersistFullManifestObserver{
    public:

        PersistFullManifestObserver(FullManifestInfo* expected_full_manifest_info):
            m_expectedFullManifestInfo(expected_full_manifest_info), m_currentIndex(0) {

        }

        virtual ABR_PERSIST_FULL_MANIFEST_RETURNS persistFullManifest(const char *data, const int length, const char *manifestUrl) {
            FullManifestInfo received = {
                data,manifestUrl
            };
            if (m_currentIndex < 9) {
                checkFullManiestnfo(&m_expectedFullManifestInfo[m_currentIndex],&received);
            } else {
                GTEST_NONFATAL_FAILURE_("Faliure: not expected more that 9 calls.");
            }
            ++m_currentIndex;
            return ABR_PERSIST_FULL_MANIFEST_SUCCESS;
        }
        void checkFullManiestnfo (FullManifestInfo* expected, FullManifestInfo* received) {
            EXPECT_EQ(expected->m3u8file,received->m3u8file);
            EXPECT_EQ(expected->url,received->url);
        }

        FullManifestInfo* m_expectedFullManifestInfo;
        int m_currentIndex;
    };

    m_thisHandler.m_PersistFullSegmentObserver.reset(static_cast<IPersistFullSegmentObserver*>(new PersistFullSegmentObserver(segmentInfo,downloadProgress,hostUris)));
    m_thisHandler.m_PersistFullManifestObserver.reset(static_cast<IPersistFullManifestObserver*>(new PersistFullManifestObserver(expected_manifest)));



    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/movies/XXX/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/movies/XXX/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "3000/1.ts\n"
            "#EXTINF:10,\n"
            "3000/2.ts\n"
            "#EXTINF:10,\n"
            "3000/3.ts\n"
            "#EXTINF:10,\n"
            "3000/4.ts\n"
            "#EXTINF:10,\n"
            "3000/5.ts\n"
            "#EXTINF:10,\n"
            "3000/6.ts\n"
            "#EXTINF:10,\n"
            "3000/7.ts\n"
            "#EXTINF:10,\n"
            "3000/8.ts\n"
            "#EXT-X-ENDLIST\n" <<
        DownloadRate(100000000) <<
        ExpectationDetail(DownloadInitialiser) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/1.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DelivererBurstPoint(1000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/2.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/3.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/4.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/5.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/6.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/7.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/8.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/movies/XXX/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());

}





TEST_F(DownloadDelivererTest, downloadAssetResumeSession) {
    using namespace abr::mocks;

    ABR_SEGMENT_INFO segmentInfo [4] = {
        {"3000/5.ts",5,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/6.ts",6,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/7.ts",7,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/8.ts",8,ABR_PERSIST_SEGMENT_COMPLETE}
    };
    ABR_DOWNLOAD_PROGRESS downloadProgress[4] = {
        {8,5,80000,50000,0},
        {8,6,80000,60000,0},
        {8,7,80000,70000,0},
        {8,8,80000,80000,0},
    };

    FullManifestInfo expected_manifest[5] = {
      {SERIALIZED_MAIN_MANIFEST,porting::string("/media/movies/XXX/master.m3u8")},
      {SERIALIZED_PLAYLIST_5,   porting::string("/media/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_6,   porting::string("/media/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_7,   porting::string("/media/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_8,   porting::string("/media/movies/XXX/variant.m3u8")}
    };

    struct PersistFullSegmentObserver: IPersistFullSegmentObserver {
        PersistFullSegmentObserver(ABR_SEGMENT_INFO* segment_info,ABR_DOWNLOAD_PROGRESS* download_progress):
            m_exepctedSegmentInfo(segment_info),m_exepctedDownloadProgress(download_progress),m_currentIndex(0) {

        }

    public:
        virtual ABR_PERSIST_FULL_SEGMENT_RETURNS persistFullSegment(const unsigned char *data, const unsigned long dataLength,
                                                                     const ABR_CHUNK_INFO *chunkInfo, ABR_SEGMENT_INFO *
                                                                    segmentInfo, ABR_DOWNLOAD_PROGRESS *downloadProgress) {
            if (m_currentIndex < 4) {
                checkSegmentInfo (&m_exepctedSegmentInfo[m_currentIndex],segmentInfo);
                checkDownloadProgress(&m_exepctedDownloadProgress[m_currentIndex],downloadProgress);
            } else {
                GTEST_NONFATAL_FAILURE_("Faliure: not expected more that 4 calls.");
            }
            ++m_currentIndex;
            return ABR_PERSIST_FULL_SEGMENT_SUCCESS;
        }
        void checkSegmentInfo(ABR_SEGMENT_INFO * expected, ABR_SEGMENT_INFO *received) {
            EXPECT_EQ(expected->_segmentIndex,received->_segmentIndex);
            EXPECT_EQ(expected->_segmentType,received->_segmentType);
            EXPECT_STREQ(expected->_segmentURL,received->_segmentURL);

        }

        void checkDownloadProgress(ABR_DOWNLOAD_PROGRESS* expected,ABR_DOWNLOAD_PROGRESS* received) {
            EXPECT_EQ(expected->_totalObjectsCount,received->_totalObjectsCount);
            EXPECT_EQ(expected->_acquiredObjectsCount,received->_acquiredObjectsCount);
            EXPECT_EQ(expected->_totalDurationMs,received->_totalDurationMs);
            EXPECT_EQ(expected->_acquiredDurationMs,received->_acquiredDurationMs);
        }

        ABR_SEGMENT_INFO* m_exepctedSegmentInfo;
        ABR_DOWNLOAD_PROGRESS* m_exepctedDownloadProgress;
        int m_currentIndex;
    };

    struct PersistFullManifestObserver: public  IPersistFullManifestObserver{
    public:

        PersistFullManifestObserver(FullManifestInfo* expected_full_manifest_info):
            m_expectedFullManifestInfo(expected_full_manifest_info), m_currentIndex(0) {

        }

        virtual ABR_PERSIST_FULL_MANIFEST_RETURNS persistFullManifest(const char *data, const int length, const char *manifestUrl) {
            FullManifestInfo received = {
                data,manifestUrl
            };
            if (m_currentIndex < 5) {
                checkFullManiestnfo(&m_expectedFullManifestInfo[m_currentIndex],&received);
            } else {
                GTEST_NONFATAL_FAILURE_("Faliure: not expected more that 5 calls.");
            }
            ++m_currentIndex;
            return ABR_PERSIST_FULL_MANIFEST_SUCCESS;
        }
        void checkFullManiestnfo (FullManifestInfo* expected, FullManifestInfo* received) {
            EXPECT_EQ(expected->m3u8file,received->m3u8file);
            EXPECT_EQ(expected->url,received->url);
        }

        FullManifestInfo* m_expectedFullManifestInfo;
        int m_currentIndex;
    };

    m_thisHandler.m_PersistFullSegmentObserver.reset(static_cast<IPersistFullSegmentObserver*>(new PersistFullSegmentObserver(segmentInfo,downloadProgress)));
    m_thisHandler.m_PersistFullManifestObserver.reset(static_cast<IPersistFullManifestObserver*>(new PersistFullManifestObserver(expected_manifest)));

    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("/media/movies/XXX/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-SOURCE:\"http://unittest/movies/XXX/master.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("/media/movies/XXX/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-KEY:METHOD=NONE\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "3000/1.ts\n"
            "#EXTINF:10,\n"
            "3000/2.ts\n"
            "#EXTINF:10,\n"
            "3000/3.ts\n"
            "#EXTINF:10,\n"
            "3000/4.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/5.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/6.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/7.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/8.ts\"\n" <<

        DownloadRate(100000000) <<
        ExpectationDetail(DownloadInitialiser) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/5.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DelivererBurstPoint(1000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/6.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/7.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/8.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("/media/movies/XXX/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());

}


static const porting::string SERIALIZED_MAIN_MANIFEST_MULTIAUDIO = porting::string(
            "#EXTM3U\n"
            "#EXT-X-SOURCE:\"http://unittest/movies/XXX/master.m3u8\"\n"
            "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
            "eng/a.m3u8\n"
            "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
            "fra/a.m3u8\n"
            "#EXT-X-STREAM-INF:BANDWIDTH=3000000,RESOLUTION=1280x1280\n"
            "variant.m3u8\n");


static const porting::string VIDEO_PLAY_LIST_1 = porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"2.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"4.ts\"\n");

static const porting::string VIDEO_PLAY_LIST_2 = porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3.ts\"\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"4.ts\"\n");

static const porting::string VIDEO_PLAY_LIST_3 = porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"4.ts\"\n");

static const porting::string VIDEO_PLAY_LIST_4 = porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:1\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXT-X-ENDLIST\n");



static const porting::string AUDIO_PLAY_LIST_1  = porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10.00,\n"
            "audio1.aac\n"
            "#EXT-X-REMOTE:DURATION=10.00,URI=\"audio2.aac\"\n"
            "#EXT-X-REMOTE:DURATION=10.00,URI=\"audio3.aac\"\n"
            "#EXT-X-REMOTE:DURATION=10.00,URI=\"audio4.aac\"\n");

static const porting::string AUDIO_PLAY_LIST_2  = porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10.00,\n"
            "audio1.aac\n"
            "#EXTINF:10.00,\n"
            "audio2.aac\n"
            "#EXT-X-REMOTE:DURATION=10.00,URI=\"audio3.aac\"\n"
            "#EXT-X-REMOTE:DURATION=10.00,URI=\"audio4.aac\"\n");


static const porting::string AUDIO_PLAY_LIST_3  = porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXTINF:10.00,\n"
            "audio1.aac\n"
            "#EXTINF:10.00,\n"
            "audio2.aac\n"
            "#EXTINF:10.00,\n"
            "audio3.aac\n"
            "#EXT-X-REMOTE:DURATION=10.00,URI=\"audio4.aac\"\n");

static const porting::string AUDIO_PLAY_LIST_4  = porting::string(
            "#EXTM3U\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXTINF:10.00,\n"
            "audio1.aac\n"
            "#EXTINF:10.00,\n"
            "audio2.aac\n"
            "#EXTINF:10.00,\n"
            "audio3.aac\n"
            "#EXTINF:10.00,\n"
            "audio4.aac\n"
            "#EXT-X-ENDLIST\n");


TEST_F(DownloadDelivererTest, downloadAssetFreshSessionMultipleAudio) {
    using namespace abr::mocks;

    ABR_SEGMENT_INFO segmentInfo [8] = {
        {"1.ts",0,ABR_PERSIST_SEGMENT_COMPLETE},
        {"audio1.aac",0,ABR_PERSIST_SEGMENT_COMPLETE},
        {"audio2.aac",1,ABR_PERSIST_SEGMENT_COMPLETE},
        {"2.ts",1,ABR_PERSIST_SEGMENT_COMPLETE},
        {"audio3.aac",2,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3.ts",2,ABR_PERSIST_SEGMENT_COMPLETE},
        {"audio4.aac",3,ABR_PERSIST_SEGMENT_COMPLETE},
        {"4.ts",3,ABR_PERSIST_SEGMENT_COMPLETE}
    };
    ABR_DOWNLOAD_PROGRESS downloadProgress[8] = {
        {4,1,40000,10000,0},
        {4,1,40000,10000,0},
        {4,2,40000,10000,0},
        {4,2,40000,20000,0},
        {4,3,40000,20000,0},
        {4,3,40000,30000,0},
        {4,4,40000,30000,0},
        {4,4,40000,40000,0},
    };

    FullManifestInfo expected_manifest[9] = {
      {SERIALIZED_MAIN_MANIFEST_MULTIAUDIO,porting::string("http://unittest/movies/XXX/master.m3u8")},
      {VIDEO_PLAY_LIST_1,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {AUDIO_PLAY_LIST_1,   porting::string("http://unittest/movies/XXX/fra/a.m3u8")},
      {AUDIO_PLAY_LIST_2,   porting::string("http://unittest/movies/XXX/fra/a.m3u8")},
      {VIDEO_PLAY_LIST_2,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {AUDIO_PLAY_LIST_3,   porting::string("http://unittest/movies/XXX/fra/a.m3u8")},
      {VIDEO_PLAY_LIST_3,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {AUDIO_PLAY_LIST_4,   porting::string("http://unittest/movies/XXX/fra/a.m3u8")},
      {VIDEO_PLAY_LIST_4,   porting::string("http://unittest/movies/XXX/variant.m3u8")}
    };

    struct PersistFullSegmentObserver: IPersistFullSegmentObserver {
        PersistFullSegmentObserver(ABR_SEGMENT_INFO* segment_info,ABR_DOWNLOAD_PROGRESS* download_progress):
            m_exepctedSegmentInfo(segment_info),m_exepctedDownloadProgress(download_progress),m_currentIndex(0) {

        }

    public:
        virtual ABR_PERSIST_FULL_SEGMENT_RETURNS persistFullSegment(const unsigned char *data, const unsigned long dataLength,
                                                                     const ABR_CHUNK_INFO *chunkInfo, ABR_SEGMENT_INFO *
                                                                    segmentInfo, ABR_DOWNLOAD_PROGRESS *downloadProgress) {
            if (m_currentIndex < 8) {
                checkSegmentInfo (&m_exepctedSegmentInfo[m_currentIndex],segmentInfo);
                checkDownloadProgress(&m_exepctedDownloadProgress[m_currentIndex],downloadProgress);
            } else {
                GTEST_NONFATAL_FAILURE_("Faliure: not expected more that 8 calls.");
            }
            ++m_currentIndex;
            return ABR_PERSIST_FULL_SEGMENT_SUCCESS;
        }
        void checkSegmentInfo(ABR_SEGMENT_INFO * expected, ABR_SEGMENT_INFO *received) {
            EXPECT_EQ(expected->_segmentIndex,received->_segmentIndex);
            EXPECT_EQ(expected->_segmentType,received->_segmentType);
            EXPECT_STREQ(expected->_segmentURL,received->_segmentURL);

        }

        void checkDownloadProgress(ABR_DOWNLOAD_PROGRESS* expected,ABR_DOWNLOAD_PROGRESS* received) {
            EXPECT_EQ(expected->_totalObjectsCount,received->_totalObjectsCount);
            EXPECT_EQ(expected->_acquiredObjectsCount,received->_acquiredObjectsCount);
            EXPECT_EQ(expected->_totalDurationMs,received->_totalDurationMs);
            EXPECT_EQ(expected->_acquiredDurationMs,received->_acquiredDurationMs);
        }

        ABR_SEGMENT_INFO* m_exepctedSegmentInfo;
        ABR_DOWNLOAD_PROGRESS* m_exepctedDownloadProgress;
        int m_currentIndex;
    };

    struct PersistFullManifestObserver: public  IPersistFullManifestObserver{
    public:

        PersistFullManifestObserver(FullManifestInfo* expected_full_manifest_info):
            m_expectedFullManifestInfo(expected_full_manifest_info), m_currentIndex(0) {

        }

        virtual ABR_PERSIST_FULL_MANIFEST_RETURNS persistFullManifest(const char *data, const int length, const char *manifestUrl) {
            FullManifestInfo received = {
                data,manifestUrl
            };
            if (m_currentIndex < 9) {
                checkFullManiestnfo(&m_expectedFullManifestInfo[m_currentIndex],&received);
            } else {
                GTEST_NONFATAL_FAILURE_("Faliure: not expected more that 9 calls.");
            }
            ++m_currentIndex;
            return ABR_PERSIST_FULL_MANIFEST_SUCCESS;
        }
        void checkFullManiestnfo (FullManifestInfo* expected, FullManifestInfo* received) {
            EXPECT_EQ(expected->m3u8file,received->m3u8file);
            EXPECT_EQ(expected->url,received->url);
        }

        FullManifestInfo* m_expectedFullManifestInfo;
        int m_currentIndex;
    };

    m_thisHandler.m_PersistFullSegmentObserver.reset(static_cast<IPersistFullSegmentObserver*>(new PersistFullSegmentObserver(segmentInfo,downloadProgress)));
    m_thisHandler.m_PersistFullManifestObserver.reset(static_cast<IPersistFullManifestObserver*>(new PersistFullManifestObserver(expected_manifest)));



    //Record expectations ... master playlist + 1 variant containing 4 x 10s segments, network conditions fixed at 3Mb/s
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/movies/XXX/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
            "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/movies/XXX/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXT-X-ENDLIST\n" <<
         DownloadRate(6000000) <<
         ExpectationDetail("http://unittest/movies/XXX/1.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
         // TS download triggers refreshStreams, subtitles enabled

        ExpectationDetail("http://unittest/movies/XXX/fra/a.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-VERSION:3\n"
            "#EXT-X-MEDIA-SEQUENCE:0\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXTINF:10,\n"
            "audio1.aac\n"
            "#EXTINF:10,\n"
            "audio2.aac\n"
            "#EXTINF:10,\n"
            "audio3.aac\n"
            "#EXTINF:10,\n"
            "audio4.aac\n"
            "#EXT-X-ENDLIST\n" <<
        // Download audio for previous TS and for the next one
        ExpectationDetail("http://unittest/movies/XXX/fra/audio1.aac", TextSegment) << RepresentativeSegmentData(300000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/fra/audio2.aac", TextSegment) << RepresentativeSegmentData(300000, 10000) <<
        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/movies/XXX/2.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        // Downlaod subtitles and then video
        ExpectationDetail("http://unittest/movies/XXX/fra/audio3.aac", TextSegment)  << RepresentativeSegmentData(300000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        // Download last subtitles and last video segment
        ExpectationDetail("http://unittest/movies/XXX/fra/audio4.aac", TextSegment)  << RepresentativeSegmentData(300000, 10000) <<
       ExpectationDetail("http://unittest/movies/XXX/4.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        // End of asset
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSelectedExtMediaName("French");
    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/movies/XXX/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}





TEST_F(DownloadDelivererTest, downloadAssetResumeSessionMultipleAudio) {
    using namespace abr::mocks;

    ABR_SEGMENT_INFO segmentInfo [6] = {
        {"2.ts",1,ABR_PERSIST_SEGMENT_COMPLETE},
        {"audio2.aac",1,ABR_PERSIST_SEGMENT_COMPLETE},
        {"audio3.aac",2,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3.ts",2,ABR_PERSIST_SEGMENT_COMPLETE},
        {"audio4.aac",3,ABR_PERSIST_SEGMENT_COMPLETE},
        {"4.ts",3,ABR_PERSIST_SEGMENT_COMPLETE},

    };
    ABR_DOWNLOAD_PROGRESS downloadProgress[6] = {
        {4,2,40000,20000,0},
        {4,2,40000,20000,0},
        {4,3,40000,20000,0},
        {4,3,40000,30000,0},
        {4,4,40000,30000,0},
        {4,4,40000,40000,0},
    };

    FullManifestInfo expected_manifest[7] = {
      {SERIALIZED_MAIN_MANIFEST_MULTIAUDIO,porting::string("http://unittest/movies/XXX/master.m3u8")},
      {VIDEO_PLAY_LIST_2,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {AUDIO_PLAY_LIST_2,   porting::string("http://unittest/movies/XXX/fra/a.m3u8")},
      {AUDIO_PLAY_LIST_3,   porting::string("http://unittest/movies/XXX/fra/a.m3u8")},
      {VIDEO_PLAY_LIST_3,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {AUDIO_PLAY_LIST_4,   porting::string("http://unittest/movies/XXX/fra/a.m3u8")},
      {VIDEO_PLAY_LIST_4,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
    };

    struct PersistFullSegmentObserver: IPersistFullSegmentObserver {
        PersistFullSegmentObserver(ABR_SEGMENT_INFO* segment_info,ABR_DOWNLOAD_PROGRESS* download_progress):
            m_exepctedSegmentInfo(segment_info),m_exepctedDownloadProgress(download_progress),m_currentIndex(0) {

        }

    public:
        virtual ABR_PERSIST_FULL_SEGMENT_RETURNS persistFullSegment(const unsigned char *data, const unsigned long dataLength,
                                                                     const ABR_CHUNK_INFO *chunkInfo, ABR_SEGMENT_INFO *
                                                                    segmentInfo, ABR_DOWNLOAD_PROGRESS *downloadProgress) {
            if (m_currentIndex < 6) {
                checkSegmentInfo (&m_exepctedSegmentInfo[m_currentIndex],segmentInfo);
                checkDownloadProgress(&m_exepctedDownloadProgress[m_currentIndex],downloadProgress);
            } else {
                GTEST_NONFATAL_FAILURE_("Faliure: not expected more that 8 calls.");
            }
            ++m_currentIndex;
            return ABR_PERSIST_FULL_SEGMENT_SUCCESS;
        }
        void checkSegmentInfo(ABR_SEGMENT_INFO * expected, ABR_SEGMENT_INFO *received) {
            EXPECT_EQ(expected->_segmentIndex,received->_segmentIndex);
            EXPECT_EQ(expected->_segmentType,received->_segmentType);
            EXPECT_STREQ(expected->_segmentURL,received->_segmentURL);

        }

        void checkDownloadProgress(ABR_DOWNLOAD_PROGRESS* expected,ABR_DOWNLOAD_PROGRESS* received) {
            EXPECT_EQ(expected->_totalObjectsCount,received->_totalObjectsCount);
            EXPECT_EQ(expected->_acquiredObjectsCount,received->_acquiredObjectsCount);
            EXPECT_EQ(expected->_totalDurationMs,received->_totalDurationMs);
            EXPECT_EQ(expected->_acquiredDurationMs,received->_acquiredDurationMs);
        }

        ABR_SEGMENT_INFO* m_exepctedSegmentInfo;
        ABR_DOWNLOAD_PROGRESS* m_exepctedDownloadProgress;
        int m_currentIndex;
    };

    struct PersistFullManifestObserver: public  IPersistFullManifestObserver{
    public:

        PersistFullManifestObserver(FullManifestInfo* expected_full_manifest_info):
            m_expectedFullManifestInfo(expected_full_manifest_info), m_currentIndex(0) {

        }

        virtual ABR_PERSIST_FULL_MANIFEST_RETURNS persistFullManifest(const char *data, const int length, const char *manifestUrl) {
            FullManifestInfo received = {
                data,manifestUrl
            };
            if (m_currentIndex < 9) {
                checkFullManiestnfo(&m_expectedFullManifestInfo[m_currentIndex],&received);
            } else {
                GTEST_NONFATAL_FAILURE_("Faliure: not expected more that 9 calls.");
            }
            ++m_currentIndex;
            return ABR_PERSIST_FULL_MANIFEST_SUCCESS;
        }
        void checkFullManiestnfo (FullManifestInfo* expected, FullManifestInfo* received) {
            EXPECT_EQ(expected->m3u8file,received->m3u8file);
            EXPECT_EQ(expected->url,received->url);
        }

        FullManifestInfo* m_expectedFullManifestInfo;
        int m_currentIndex;
    };

    m_thisHandler.m_PersistFullSegmentObserver.reset(static_cast<IPersistFullSegmentObserver*>(new PersistFullSegmentObserver(segmentInfo,downloadProgress)));
    m_thisHandler.m_PersistFullManifestObserver.reset(static_cast<IPersistFullManifestObserver*>(new PersistFullManifestObserver(expected_manifest)));



    //Record expectations ... master playlist + 1 variant containing 4 x 10s segments, network conditions fixed at 3Mb/s
    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/movies/XXX/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
            "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/movies/XXX/variant.m3u8", Playlist) <<
           VIDEO_PLAY_LIST_1 <<
         DownloadRate(6000000) <<
         ExpectationDetail("http://unittest/movies/XXX/2.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
         // TS download triggers refreshStreams, subtitles enabled

        ExpectationDetail("http://unittest/movies/XXX/fra/a.m3u8", Playlist) <<
            AUDIO_PLAY_LIST_1 <<
        // Download audio for previous TS and for the next one
        ExpectationDetail("http://unittest/movies/XXX/fra/audio2.aac", TextSegment) << RepresentativeSegmentData(300000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/fra/audio3.aac", TextSegment) << RepresentativeSegmentData(300000, 10000) <<
        DownloadRate(3000000) <<
        ExpectationDetail("http://unittest/movies/XXX/3.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/fra/audio4.aac", TextSegment)  << RepresentativeSegmentData(300000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/4.ts", Segment) << RepresentativeSegmentData(3000000, 10000) <<
        // End of asset
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSelectedExtMediaName("French");
    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/movies/XXX/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());
}



#ifdef ABR_BYTE_RANGE_SUPPORTED



TEST_F(DownloadDelivererTest, downloadAssetWithByteRangeFreshSession) {
    using namespace abr::mocks;

    ABR_SEGMENT_INFO segmentInfo [8] = {
        {"3000/_1_movie_part1.ts",1,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/_2_movie_part1.ts",2,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/_3_movie_part1.ts",3,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/_4_movie_part1.ts",4,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/_5_movie_part2.ts",5,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/_6_movie_part2.ts",6,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/_7_movie_part2.ts",7,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/_8_movie_part2.ts",8,ABR_PERSIST_SEGMENT_COMPLETE}
    };
    ABR_DOWNLOAD_PROGRESS downloadProgress[8] = {
        {8,1,80000,10000,0},
        {8,2,80000,20000,0},
        {8,3,80000,30000,0},
        {8,4,80000,40000,0},
        {8,5,80000,50000,0},
        {8,6,80000,60000,0},
        {8,7,80000,70000,0},
        {8,8,80000,80000,0},
    };

    FullManifestInfo expected_manifest[9] = {
      {SERIALIZED_MAIN_MANIFEST,porting::string("http://unittest/movies/XXX/master.m3u8")},
      {SERIALIZED_PLAYLIST_WITH_BYTERANGE_1,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_WITH_BYTERANGE_2,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_WITH_BYTERANGE_3,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_WITH_BYTERANGE_4,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_WITH_BYTERANGE_5,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_WITH_BYTERANGE_6,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_WITH_BYTERANGE_7,   porting::string("http://unittest/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_WITH_BYTERANGE_8,   porting::string("http://unittest/movies/XXX/variant.m3u8")}
    };

    struct PersistFullSegmentObserver: IPersistFullSegmentObserver {
        PersistFullSegmentObserver(ABR_SEGMENT_INFO* segment_info,ABR_DOWNLOAD_PROGRESS* download_progress):
            m_exepctedSegmentInfo(segment_info),m_exepctedDownloadProgress(download_progress),m_currentIndex(0) {

        }

    public:
        virtual ABR_PERSIST_FULL_SEGMENT_RETURNS persistFullSegment(const unsigned char *data, const unsigned long dataLength,
                                                                     const ABR_CHUNK_INFO *chunkInfo, ABR_SEGMENT_INFO *
                                                                    segmentInfo, ABR_DOWNLOAD_PROGRESS *downloadProgress) {
            if (m_currentIndex < 8) {
                checkSegmentInfo (&m_exepctedSegmentInfo[m_currentIndex],segmentInfo);
                checkDownloadProgress(&m_exepctedDownloadProgress[m_currentIndex],downloadProgress);
            } else {
                GTEST_NONFATAL_FAILURE_("Faliure: not expected more that 8 calls.");
            }
            ++m_currentIndex;
            return ABR_PERSIST_FULL_SEGMENT_SUCCESS;
        }
        void checkSegmentInfo(ABR_SEGMENT_INFO * expected, ABR_SEGMENT_INFO *received) {
            EXPECT_EQ(expected->_segmentIndex,received->_segmentIndex);
            EXPECT_EQ(expected->_segmentType,received->_segmentType);
            EXPECT_STREQ(expected->_segmentURL,received->_segmentURL);

        }

        void checkDownloadProgress(ABR_DOWNLOAD_PROGRESS* expected,ABR_DOWNLOAD_PROGRESS* received) {
            EXPECT_EQ(expected->_totalObjectsCount,received->_totalObjectsCount);
            EXPECT_EQ(expected->_acquiredObjectsCount,received->_acquiredObjectsCount);
            EXPECT_EQ(expected->_totalDurationMs,received->_totalDurationMs);
            EXPECT_EQ(expected->_acquiredDurationMs,received->_acquiredDurationMs);
        }

        ABR_SEGMENT_INFO* m_exepctedSegmentInfo;
        ABR_DOWNLOAD_PROGRESS* m_exepctedDownloadProgress;
        int m_currentIndex;
    };

    struct PersistFullManifestObserver: public  IPersistFullManifestObserver{
    public:

        PersistFullManifestObserver(FullManifestInfo* expected_full_manifest_info):
            m_expectedFullManifestInfo(expected_full_manifest_info), m_currentIndex(0) {

        }

        virtual ABR_PERSIST_FULL_MANIFEST_RETURNS persistFullManifest(const char *data, const int length, const char *manifestUrl) {
            FullManifestInfo received = {
                data,manifestUrl
            };
            if (m_currentIndex < 9) {
                checkFullManiestnfo(&m_expectedFullManifestInfo[m_currentIndex],&received);
            } else {
                GTEST_NONFATAL_FAILURE_("Faliure: not expected more that 9 calls.");
            }
            ++m_currentIndex;
            return ABR_PERSIST_FULL_MANIFEST_SUCCESS;
        }
        void checkFullManiestnfo (FullManifestInfo* expected, FullManifestInfo* received) {
            EXPECT_EQ(expected->m3u8file,received->m3u8file);
            EXPECT_EQ(expected->url,received->url);
        }

        FullManifestInfo* m_expectedFullManifestInfo;
        int m_currentIndex;
    };

    m_thisHandler.m_PersistFullSegmentObserver.reset(static_cast<IPersistFullSegmentObserver*>(new PersistFullSegmentObserver(segmentInfo,downloadProgress)));
    m_thisHandler.m_PersistFullManifestObserver.reset(static_cast<IPersistFullManifestObserver*>(new PersistFullManifestObserver(expected_manifest)));



    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("http://unittest/movies/XXX/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("http://unittest/movies/XXX/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:VOD\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000@0\n"
            "3000/movie_part1.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part1.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part1.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part1.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000@0\n"
            "3000/movie_part2.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part2.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part2.ts\n"
            "#EXTINF:10,\n"
            "#EXT-X-BYTERANGE:3750000\n"
            "3000/movie_part2.ts\n"
            "#EXT-X-ENDLIST\n" <<
        DownloadRate(100000000) <<
        ExpectationDetail(DownloadInitialiser) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part1.ts", Segment) << HttpByteRange(3750000,0) << RepresentativeSegmentData(3000000, 10000) <<
        DelivererBurstPoint(1000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part1.ts", Segment) << HttpByteRange(3750000,3750000) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part1.ts", Segment) << HttpByteRange(3750000,3750000*2) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part1.ts", Segment) << HttpByteRange(3750000,3750000*3) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part2.ts", Segment) << HttpByteRange(3750000,0) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part2.ts", Segment) << HttpByteRange(3750000,3750000) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part2.ts", Segment) << HttpByteRange(3750000,3750000*2) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part2.ts", Segment) << HttpByteRange(3750000,3750000*3) << RepresentativeSegmentData(3000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("http://unittest/movies/XXX/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());

}


TEST_F(DownloadDelivererTest, downloadAssetWithByteRangeResumeSession) {
    using namespace abr::mocks;

    ABR_SEGMENT_INFO segmentInfo [4] = {
        {"3000/_5_movie_part2.ts",5,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/_6_movie_part2.ts",6,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/_7_movie_part2.ts",7,ABR_PERSIST_SEGMENT_COMPLETE},
        {"3000/_8_movie_part2.ts",8,ABR_PERSIST_SEGMENT_COMPLETE}
    };

    ABR_DOWNLOAD_PROGRESS downloadProgress[4] = {
        {8,5,80000,50000,0},
        {8,6,80000,60000,0},
        {8,7,80000,70000,0},
        {8,8,80000,80000,0},
    };

    FullManifestInfo expected_manifest[9] = {
      {SERIALIZED_MAIN_MANIFEST,porting::string("/media/movies/XXX/master.m3u8")},
      {SERIALIZED_PLAYLIST_WITH_BYTERANGE_5,   porting::string("/media/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_WITH_BYTERANGE_6,   porting::string("/media/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_WITH_BYTERANGE_7,   porting::string("/media/movies/XXX/variant.m3u8")},
      {SERIALIZED_PLAYLIST_WITH_BYTERANGE_8,   porting::string("/media/movies/XXX/variant.m3u8")}
    };

    struct PersistFullSegmentObserver: IPersistFullSegmentObserver {
        PersistFullSegmentObserver(ABR_SEGMENT_INFO* segment_info,ABR_DOWNLOAD_PROGRESS* download_progress):
            m_exepctedSegmentInfo(segment_info),m_exepctedDownloadProgress(download_progress),m_currentIndex(0) {

        }

    public:
        virtual ABR_PERSIST_FULL_SEGMENT_RETURNS persistFullSegment(const unsigned char *data, const unsigned long dataLength,
                                                                     const ABR_CHUNK_INFO *chunkInfo, ABR_SEGMENT_INFO *
                                                                    segmentInfo, ABR_DOWNLOAD_PROGRESS *downloadProgress) {
            if (m_currentIndex < 4) {
                checkSegmentInfo (&m_exepctedSegmentInfo[m_currentIndex],segmentInfo);
                checkDownloadProgress(&m_exepctedDownloadProgress[m_currentIndex],downloadProgress);
            } else {
                GTEST_NONFATAL_FAILURE_("Faliure: not expected more that 4 calls.");
            }
            ++m_currentIndex;
            return ABR_PERSIST_FULL_SEGMENT_SUCCESS;
        }
        void checkSegmentInfo(ABR_SEGMENT_INFO * expected, ABR_SEGMENT_INFO *received) {
            EXPECT_EQ(expected->_segmentIndex,received->_segmentIndex);
            EXPECT_EQ(expected->_segmentType,received->_segmentType);
            EXPECT_STREQ(expected->_segmentURL,received->_segmentURL);

        }

        void checkDownloadProgress(ABR_DOWNLOAD_PROGRESS* expected,ABR_DOWNLOAD_PROGRESS* received) {
            EXPECT_EQ(expected->_totalObjectsCount,received->_totalObjectsCount);
            EXPECT_EQ(expected->_acquiredObjectsCount,received->_acquiredObjectsCount);
            EXPECT_EQ(expected->_totalDurationMs,received->_totalDurationMs);
            EXPECT_EQ(expected->_acquiredDurationMs,received->_acquiredDurationMs);
        }

        ABR_SEGMENT_INFO* m_exepctedSegmentInfo;
        ABR_DOWNLOAD_PROGRESS* m_exepctedDownloadProgress;
        int m_currentIndex;
    };

    struct PersistFullManifestObserver: public  IPersistFullManifestObserver{
    public:

        PersistFullManifestObserver(FullManifestInfo* expected_full_manifest_info):
            m_expectedFullManifestInfo(expected_full_manifest_info), m_currentIndex(0) {

        }

        virtual ABR_PERSIST_FULL_MANIFEST_RETURNS persistFullManifest(const char *data, const int length, const char *manifestUrl) {
            FullManifestInfo received = {
                data,manifestUrl
            };
            if (m_currentIndex < 5) {
                checkFullManiestnfo(&m_expectedFullManifestInfo[m_currentIndex],&received);
            } else {
                GTEST_NONFATAL_FAILURE_("Faliure: not expected more that 5 calls.");
            }
            ++m_currentIndex;
            return ABR_PERSIST_FULL_MANIFEST_SUCCESS;
        }
        void checkFullManiestnfo (FullManifestInfo* expected, FullManifestInfo* received) {
            EXPECT_EQ(expected->m3u8file,received->m3u8file);
            EXPECT_EQ(expected->url,received->url);
        }

        FullManifestInfo* m_expectedFullManifestInfo;
        int m_currentIndex;
    };

    m_thisHandler.m_PersistFullSegmentObserver.reset(static_cast<IPersistFullSegmentObserver*>(new PersistFullSegmentObserver(segmentInfo,downloadProgress)));
    m_thisHandler.m_PersistFullManifestObserver.reset(static_cast<IPersistFullManifestObserver*>(new PersistFullManifestObserver(expected_manifest)));

    ASSERT_NO_FATAL_FAILURE(
        *m_testDownloaderType <<
        DownloadRate(100000000) <<
        ExpectationDetail("/media/movies/XXX/master.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-SOURCE:\"http://unittest/movies/XXX/master.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n" <<
        ExpectationDetail("/media/movies/XXX/variant.m3u8", Playlist) <<
            "#EXTM3U\n"
            "#EXT-X-PLAYLIST-TYPE:EVENT\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "3000/_1_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_2_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_3_movie_part1.ts\n"
            "#EXTINF:10,\n"
            "3000/_4_movie_part1.ts\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=3750000@0\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=3750000@3750000\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=3750000@7500000\n"
            "#EXT-X-REMOTE:DURATION=10,URI=\"3000/movie_part2.ts\",BYTERANGE=3750000@11250000\n" <<
        DownloadRate(100000000) <<
        ExpectationDetail(DownloadInitialiser) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part2.ts", Segment) << HttpByteRange(3750000,0) << RepresentativeSegmentData(3000000, 10000) <<
        DelivererBurstPoint(1000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part2.ts", Segment) << HttpByteRange(3750000,3750000) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part2.ts", Segment) << HttpByteRange(3750000,3750000*2) << RepresentativeSegmentData(3000000, 10000) <<
        ExpectationDetail("http://unittest/movies/XXX/3000/movie_part2.ts", Segment) << HttpByteRange(3750000,3750000*3) << RepresentativeSegmentData(3000000, 10000) <<
        DownloadFromExpectations::End()
        );

    m_chunkPreprocessor->setSegments(m_testDownloaderType.get());
    //Tune before kicking off the thread so that we know how it will start off.
    m_bufferReceiver->setChannel(abr::porting::string("/media/movies/XXX/master.m3u8"), 0, ABR_POSITION_START_POINT, true);
    m_bufferReceiver->start();
    m_chunkPreprocessor->waitForAllSegmentsToBeAccepted();
    m_bufferReceiver->shutdown();
    EXPECT_TRUE(m_chunkPreprocessor->allConsumed());
    EXPECT_FALSE(m_bandwidthPolicy->usedPandaAlgorithm());

}


#endif


#endif


}//network_tests

}// abr
