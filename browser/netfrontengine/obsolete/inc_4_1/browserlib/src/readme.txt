=======================================================================
=                                                        2008/02/29   =
=                          BrowserLIB v3.1                            =
=                                                                     =
=                             readme.txt                              =
=                                                                     =
=======================================================================

----------------
1. Introduction
----------------

This document contains information that should be referred to before using this release.


---------------------------
2. Contents of This Package
---------------------------
readme.txt	-	This document.
src		-	source tree

2.1 Package Overview
--------------------
Name: BrowserLIB(std) v3.1 tested release
Product ID:
Contents:
Operation check environment: win32app.exe (Win32 SDK)

2.2 Directory Structure
------------------------
# [Required] This description differs for each package.

The directory structure and major files in this package are as follows:

 /
 +- readme.txt
 |
 +- application
 |    |
 |    +- browser        Browser Sample Application
 |    +- debugger       Debug Tools
 |    +- downloader     Downloader Sample Application
 |    +- hellosvg       SVG Library Sample Application
 |
 +- browserlib
 |    |
 |    +- common         Common Library
 |    +- favicon        Favicon Module
 |    +- feed           Feed Module
 |    +- vodafone       Vodafone Module
 |
 +- dnlder
 |
 +- svglib
 |
 +- slim, package       NFB/3.4 SP15
 |
 +- tool
 
2.3 Sources Included in This Package
-------------------------------------
This release is based on NetFront v3.4 sp16

2.4 Release History
-------------------
2007/10/31  beta release with NFB/3.4 SP15
2007/11/30  v3.0 release with NFB/3.4 SP15
2008/02/01  v3.1 merged version with NFB/3.4 SP16
2008/02/29  v3.1 tested version with NFB/3.4 SP16

--------------------------
3. How to Use This Package
--------------------------
# [Required] The description of each item in "3. How to Use Package" differs for each package.

3.1 Document to Refer to First
------------------------------
# [Required]

- Browser Library documents.
http://hqweb1.access.co.jp/hq/docdl/dclist.php?scid=23
NetFront Browser v3 Browser Library API Specification Rev.3.1
NetFront Browser v3 Browser Library Porting Guide Rev.3.1

- Download Library documents
http://hqweb1.access.co.jp/hq/docdl/dclist.php?scid=31
NetFront Download Library API Specification Rev.1.0.0
NetFront Download Library Porting Guide Rev.1.0.0

- SVG Library documents
NetFront Browser v3.4 SVG Library API Specification Rev.1.0
NetFront Browser v3.4 SVG Library Porting Guide Rev.1.0

3.2 How to Use the Sample Programs
----------------------------------

Microsoft Visual C++ 6.0 is required.

project file to build sample program:
    application/browser/build/msvc6prj/win32app.dsw
    application/downloader/build/msvc6prj/NetFront3dnlder.dsw
    application/hellosvg/build/msvc6prj/hellosvg.dsw


3.3 How to Port
----------------
Copy these files below to your source tree.
    browserlib/*
    dnlder/*
    svglib/*

3.4 How to Build
----------------
Prepare following before building.
 - Source code of Browser Library
 - Header file including private header of Browser Library
 - Compiler that is suitable for target device

Build static library.
 - Define SLIM_BUILDING_LIBRARIES using compile option

Release following to customer.
 - Static library of Browser Library
 - Public header files
 - Documents
 - Sample source code for application

"Public header files" means header files that exist under following paths.
But header files under "private" directory are not public.
 - (package_top)/browserlib/common/slim
 - (package_top)/browserlib/favicon/slim
 - (package_top)/browserlib/feed/slim
 - (package_top)/browserlib/vodafone/browsercore/slim
 - (package_top)/browserlib/vodafone/browserlib/slim
 - (package_top)/slim/slim

--------------------------
4. Changes
--------------------------
BrowserLib v3.0
- Add new argument to TBrowserLib_CheckWAPInputFormat.
    slim_int in_charset : Charset of in_value(SLIM_CHARSET_XXX)

BrowserLib v3.1
- Use NFB v3.4.1 as core(service pack 16)
- Available libdrm.
- Available SwiftNavi.
- Available WebDataModule.
- Available TBrowserLib_WindowResize().
- Available window.setFullScreen() of JavaScript.
- Make fRequestConnectionProc be called by XMLHttpRequest.
- Implement sample code of slimIsYieldingPeer().
- Implement sample code of PageThumbnail.

- Fix invalid drawing in PagePilot.
- Fix invalid drawing in Frameset.
- Fix crash bug in no memory case.

BrowserLib v3.1 tested version
- Fix a problem that PageThumbnail makes a draw context invalid.
-- To avoid the problem, add following callbacks.
 TBrowserLibCallBacks::fGetPageThumbnailDrawContextProc
 TBrowserLibCallBacks::fReleasePageThumbnailDrawContextProc
-- fGetPageThumbnailDrawContextProc returns a draw context for PageThumbnail.
-- fReleasePageThumbnailDrawContextProc does nothing.
# Refer to Win32Cmd_GetBrowserLibCallBacks() at win32cmd.c
-- For more information, refer to <pieris:0019765>.

--------------------------
5. Limitation
--------------------------
- [Issue]In VP and Virtual Canvas and Frameset, root pane can scroll.
  - [Solution]Inhibit scrolling in root pane of frameset.
- If disable Smart Focus Move, TBrowserLib_WindowUIGuidance() doesn't work in iframe.
- Incident Report
  - 0013594 In Virtual Pointer, Leave Drag Mode doesn't work on Google map.
  - 0007693 "javascript:alert('%')" cannot be worked in RefApp.

For more information, refer to "Incident Report" category of BrowserLib project at pieris.
http://pieris1.access.co.jp/tracker/main/login_page.php

---------------------------
6. Upgrade Guide for Unicon
---------------------------
- TBrowserLib_MakeAbsoluteURLSS() accepts slim_nil as out_buf.
  - In that case, this API returns the size of absolute URL(byte).
- Obsolete TBrowserLib_Unicon_EnableFileScheme().
  - Set TBrowserPref::fDisableFilep to enable file scheme.
- Obsolete following file scheme peers: use file peer instead.
  - slimFileSchemeOpenPeer
  - slimFileSchemeClosePeer
  - slimFileSchemeReadPeer
- To use DRM
  - Ask questions about libdrm of nmcs_browser@access.co.jp
  - Ask license for libdrm of brokerage department.
  - Define BROWSERLIB_CONFIG_USE_DRM at "config.h" to use libdrm.


-----------
7. Support
-----------

If you check progress of BrowserLib,
please refer to BrowserLib project of pieris.

If you need account of BrowserLib project, please send an e-mail.

Browser Library Development Team (browserlib_dev_o@access.co.jp)

-------------------------------
8. Intellectual Property Rights
-------------------------------

* The copyrights relating to this product belong to ACCESS CO., LTD.
  If the copyright notices are included separately in a program or document, the copyright is the property of the copyright holder.
  Copyright (C) 1996-2008 ACCESS CO., LTD.

* All other trademarks, logos and trade names mentioned in the document are the property of their respective owners.
* Rights relating to the functions, licenses, trademarks and other intellectual property of this product are set forth in detail in each of the relevant documents.
* No one may delete or in any manner alter the copyright, trademark or other proprietary right notices of ACCESS CO., LTD. or any other third party appearing on or within this product; and no one may add any mark or indication to this product which is similar to, or may be confused with, the copyright or other proprietary marks or notices of ACCESS CO., LTD. or any third party.
