/*
 * Copyright (c) 2015: NDS Limited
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

#include "DocTypeSnifferTest.h"


namespace abr {
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
    TEST_F(DocTypeSnifferTest, testTheSniffer) {
        porting::string s("#EXTM3U\n#EXT-X-TARGETDURATION:4\n#EXT-X-MEDIA-SEQUENCE:0\n#EXTINF:4, no desc\ntestApple-1_00001.ts");
        EXPECT_EQ(DocTypeSniffer::M3U8, DocTypeSniffer::sniffFirstLine(porting::vector<char>(s.begin(), s.end())));
        s = "WEBVTT\nSOME STUFF";
        EXPECT_EQ(DocTypeSniffer::WEBVTT, DocTypeSniffer::sniffFirstLine(porting::vector<char>(s.begin(), s.end())));
        s = "<MPD>\n</MPD>";
        EXPECT_EQ(DocTypeSniffer::XML, DocTypeSniffer::sniffFirstLine(porting::vector<char>(s.begin(), s.end())));
        s = "<!-- Look at this lovely comment!--><MPD>\n</MPD>";
        EXPECT_EQ(DocTypeSniffer::XML, DocTypeSniffer::sniffFirstLine(porting::vector<char>(s.begin(), s.end())));
        s = "\xef\xbb\xbf<!-- Look at this lovely comment!--><MPD>\n</MPD>";
        EXPECT_EQ(DocTypeSniffer::XML, DocTypeSniffer::sniffFirstLine(porting::vector<char>(s.begin(), s.end())));
        s = "Well HELLLLLO Mr Lincoln";
        EXPECT_EQ(DocTypeSniffer::UNKNOWN, DocTypeSniffer::sniffFirstLine(porting::vector<char>(s.begin(), s.end())));
    }

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

} // namespace abr
