/*
 * Copyright (c) 2011: NDS Limited 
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

#include "URITest.h"
#include "Uri.h"
#include "StringOverlay.h"
#include "GtestHelper.h"

namespace abr {


TEST_F(UriTest, testUriConstruction) {

    // Construct using 1 string parameter
    {
        porting::string uri1("http://server.com/dir1/dir2/file.ext");
        porting::string uri2("/dir1/dir2/file.ext");
        porting::string uri3("file.ext");
        
        Uri uriAbsolute(uri1);
        Uri uriRelative(uri2);
        Uri uriFragment(uri3);

        EXPECT_EQ(Uri::URI_TYPE_ABSOLUTE, uriAbsolute.getType());
        EXPECT_EQ(Uri::URI_TYPE_RELATIVE, uriRelative.getType());
        EXPECT_EQ(Uri::URI_TYPE_FRAGMENT, uriFragment.getType());
    }
    
    //Construct using string overlay and a base uri
    {
        porting::string base1("");
        porting::string base2("http://server.com/");
        porting::string base3("http://server.com/base1/");
        porting::string base4("http://server.com/base1/base2/");

        Uri uriBase1(base1);
        Uri uriBase2(base2);
        Uri uriBase3(base3);
        Uri uriBase4(base4);

        porting::string uri1("http://server.com/dir1/dir2/file.ext");
        porting::string uri2("dir1/dir2/file.ext");
        porting::string uri3("dir2/file.ext");
        porting::string uri4("/dir3/dir4/file.ext");

        StringOverlay so1(uri1.c_str(), uri1.length());
        StringOverlay so2(uri2.c_str(), uri2.length());
        StringOverlay so3(uri3.c_str(), uri3.length());
        StringOverlay so4(uri4.c_str(), uri4.length());
           
        Uri concatenated1(so1, uriBase1);
        Uri concatenated2(so2, uriBase2);
        Uri concatenated3(so3, uriBase3);
        Uri concatenated4(so4, uriBase4);

        EXPECT_STREQ(uri1.c_str(), concatenated1.operator const porting::string &().c_str());
        EXPECT_STREQ((base2  + uri2).c_str(), concatenated2.operator const porting::string &().c_str());
        EXPECT_STREQ((base3 + uri3).c_str(), concatenated3.operator const porting::string &().c_str());
        EXPECT_STREQ("http://server.com/dir3/dir4/file.ext", concatenated4.operator const porting::string &().c_str());
    }
}

TEST_F(UriTest, testUriRemoveExtension) {
    Uri uriWithExt1("http://server.com/dir1/file.ext?.ext1");
    Uri uriWithExt2("http://server.com/file.ext");
    Uri uriWithExt3("file.ext");
    Uri uriWithExt4("");


    porting::string uri1 = static_cast<porting::string>(uriWithExt1.removeExtension());
    porting::string uri2 = static_cast<porting::string>(uriWithExt2.removeExtension());
    porting::string uri3 = static_cast<porting::string>(uriWithExt3.removeExtension());
    porting::string uri4 = static_cast<porting::string>(uriWithExt4.removeExtension());

    EXPECT_STREQ("http://server.com/dir1/file.",uri1.c_str());
    EXPECT_STREQ("http://server.com/file.",uri2.c_str());
    EXPECT_STREQ("file.",uri3.c_str());
    EXPECT_STREQ("",uri4.c_str());
}


TEST_F(UriTest, testGetExtension) {

    porting::string test1("http://server.com/dir1/dir2/file.ext");
    porting::string test2("/dir1/dir2/file.ext");
    porting::string test3("file.ext");
    porting::string test4("");
    porting::string test5("http://server.com/");
    porting::string test6("http://server.com.bob/folder");


    Uri uri1(test1);
    Uri uri2(test2);
    Uri uri3(test3);
    Uri uri4(test4);
    Uri uri5(test5);
    Uri uri6(test6);

    EXPECT_STREQ("ext", uri1.getExtension().c_str());
    EXPECT_STREQ("ext", uri2.getExtension().c_str());
    EXPECT_STREQ("ext", uri3.getExtension().c_str());
    EXPECT_STREQ("", uri4.getExtension().c_str());
    EXPECT_STREQ("", uri5.getExtension().c_str());
    EXPECT_STREQ("", uri6.getExtension().c_str());
}

TEST_F(UriTest, testAppendingPaths) {
    porting::string uri1("http://server.com/dir1/dir2/file.ext");
    porting::string uri2("/dir1/dir2/");
    porting::string uri3("/dir1/dir2/file.ext");
    porting::string uri4("file.ext");
    porting::string uri5("http://server.com/dir1/dir2/");

    const Uri uriBase("http://server.com");
    EXPECT_EQ(Uri::URI_TYPE_ABSOLUTE, uriBase.getType());

    Uri uriAppend = uriBase / uri2;
    EXPECT_EQ(Uri::URI_TYPE_ABSOLUTE, uriAppend.getType());
    EXPECT_EQ(uri5, static_cast<porting::string>(uriAppend));

    Uri uriAppend2 = uriBase / uri3;
    EXPECT_EQ(Uri::URI_TYPE_ABSOLUTE, uriAppend2.getType());
    EXPECT_EQ(uri1, static_cast<porting::string>(uriAppend2));
    
    Uri uriAppend3 = uriBase / uri2 / uri4;
    EXPECT_EQ(Uri::URI_TYPE_ABSOLUTE, uriAppend3.getType());
    EXPECT_EQ(uri1, static_cast<porting::string>(uriAppend3));

    Uri uriAppend4 = Uri(uri5) / uri4;
    EXPECT_EQ(Uri::URI_TYPE_ABSOLUTE, uriAppend4.getType());
    EXPECT_EQ(uri1, static_cast<porting::string>(uriAppend4));
}

TEST_F(UriTest, testRemovingDots) {
    Uri uriWithDots1("/a/b/c/./../../g");
    Uri uriWithDots2("mid/content=5/../6");
    Uri uriWithDots3("http://server.com/dir1/./dir2/file.ext?test");
    Uri uriWithDots4("http://server.com/dir1/./dir2/../file.ext?test");

    uriWithDots1.removeDotSegments();
    EXPECT_EQ(porting::string("/a/g"), static_cast<porting::string>(uriWithDots1));

    uriWithDots2.removeDotSegments();
    EXPECT_EQ(porting::string("mid/6"), static_cast<porting::string>(uriWithDots2));

    uriWithDots3.removeDotSegments();
    EXPECT_EQ(porting::string("http://server.com/dir1/dir2/file.ext?test"), static_cast<porting::string>(uriWithDots3));

    uriWithDots4.removeDotSegments();
    EXPECT_EQ(porting::string("http://server.com/dir1/file.ext?test"), static_cast<porting::string>(uriWithDots4));
}

TEST_F(UriTest, testConcatenateURIs) {
    const porting::string server("http://server.com");
    const porting::string dir1("dir1");
    const porting::string dir1Slash("dir1/");
    const porting::string dir2("dir2");
    const porting::string dir2Slash("dir2/");
    const porting::string fileExt("file.ext");
    const porting::string absDir1("/dir1");
    const porting::string absDir1Slash("/dir1/");
    const porting::string absDir1Dir2("/dir1/dir2");
    const porting::string absDir1Dir2Slash("/dir1/dir2/");
    const porting::string absDir1Dir2FileExt("/dir1/dir2/file.ext");
    const porting::string serverDir1("http://server.com/dir1");
    const porting::string serverDir1Slash("http://server.com/dir1/");
    const porting::string serverDir1Dir2("http://server.com/dir1/dir2");
    const porting::string serverDir1Dir2Slash("http://server.com/dir1/dir2/");
    const porting::string fullUri("http://server.com/dir1/dir2/file.ext");
    const porting::string dir2FileExt("dir2/file.ext");
    const porting::string dir1dir2FileExt("dir1/dir2/file.ext");
    
    // if one value is empty, use the other one
    EXPECT_EQ(fullUri, Uri::concatenateURIs(fullUri, porting::string()));
    EXPECT_EQ(fullUri, Uri::concatenateURIs(porting::string(), fullUri));
    // if the second value is an absolute Uri, use it
    EXPECT_EQ(fullUri, Uri::concatenateURIs(serverDir1, fullUri));

    EXPECT_EQ(fullUri, Uri::concatenateURIs(serverDir1Dir2, fileExt));
    EXPECT_EQ(fullUri, Uri::concatenateURIs(serverDir1, dir2FileExt));
    EXPECT_EQ(fullUri, Uri::concatenateURIs(serverDir1Dir2, absDir1Dir2FileExt));
    
    EXPECT_EQ(fullUri, Uri::concatenateURIs(server, absDir1Dir2FileExt));
    EXPECT_EQ(serverDir1Dir2, Uri::concatenateURIs(server, absDir1Dir2));
    EXPECT_EQ(serverDir1, Uri::concatenateURIs(server, dir1));
    EXPECT_EQ(serverDir1Slash, Uri::concatenateURIs(server, dir1Slash));
    EXPECT_EQ(serverDir1Dir2, Uri::concatenateURIs(serverDir1, dir2));
    EXPECT_EQ(serverDir1Dir2, Uri::concatenateURIs(serverDir1Slash, dir2));
    EXPECT_EQ(serverDir1Dir2Slash, Uri::concatenateURIs(server, absDir1Dir2Slash));
    EXPECT_EQ(serverDir1Dir2Slash, Uri::concatenateURIs(serverDir1, dir2Slash));
    EXPECT_EQ(serverDir1Dir2Slash, Uri::concatenateURIs(serverDir1Slash, dir2Slash));

    EXPECT_EQ(absDir1Dir2FileExt, Uri::concatenateURIs(absDir1Dir2, fileExt));
    EXPECT_EQ(dir2FileExt, Uri::concatenateURIs(dir2, fileExt));
    EXPECT_EQ(dir1dir2FileExt, Uri::concatenateURIs(dir1, Uri::concatenateURIs(dir2, fileExt)));

    EXPECT_EQ(absDir1Dir2Slash, Uri::concatenateURIs(absDir1Slash, absDir1Dir2Slash));
    EXPECT_EQ(absDir1Dir2Slash, Uri::concatenateURIs(dir1Slash, absDir1Dir2Slash));

}

TEST_F(UriTest, testEnsureTrailingSlash) {
    Uri uriWithDots1("/a/b/c");
    Uri uriWithDots2("mid/content=5/../6");
    Uri uriWithDots3("http://server.com/dir1/./dir2/file.ext?test");
    Uri uriWithDots4("http://server.com/dir1/./dir2/../file.ext?test");

    uriWithDots1.ensureTrailingSlash();
    EXPECT_EQ(porting::string("/a/b/c/"), static_cast<porting::string>(uriWithDots1));

    uriWithDots2.ensureTrailingSlash();
    EXPECT_EQ(porting::string("mid/content=5/../6/"), static_cast<porting::string>(uriWithDots2));

    uriWithDots3.ensureTrailingSlash();
    EXPECT_EQ(porting::string("http://server.com/dir1/./dir2/file.ext?test/"), static_cast<porting::string>(uriWithDots3));

    uriWithDots4.ensureTrailingSlash();
    EXPECT_EQ(porting::string("http://server.com/dir1/./dir2/../file.ext?test/"), static_cast<porting::string>(uriWithDots4));
}

}   // namespace abr

