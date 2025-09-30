/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD. All rights reserved.
 *
 * This is a derivative work of the original copyrighted work of
 * University of Cambridge, the copyright of which is reserved
 * by University of Cambridge.
 *
 */

/*************************************************
*      Perl-Compatible Regular Expressions       *
*************************************************/

/* PCRE is a library of functions to support regular expressions whose syntax
and semantics are as close as possible to those of the Perl 5 language.

                       Written by Philip Hazel
           Copyright (c) 1997-2008 University of Cambridge

-----------------------------------------------------------------------------
Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

    * Redistributions of source code must retain the above copyright notice,
      this list of conditions and the following disclaimer.

    * Redistributions in binary form must reproduce the above copyright
      notice, this list of conditions and the following disclaimer in the
      documentation and/or other materials provided with the distribution.

    * Neither the name of the University of Cambridge nor the names of its
      contributors may be used to endorse or promote products derived from
      this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
POSSIBILITY OF SUCH DAMAGE.
-----------------------------------------------------------------------------
*/

/* The value of LINK_SIZE determines the number of bytes used to store links
   as offsets within the compiled regex. The default is 2, which allows for
   compiled patterns up to 64K long. This covers the vast majority of cases.
   However, PCRE can also be compiled to use 3 or 4 bytes instead. This allows
   for longer patterns in extreme cases. On systems that support it,
   "configure" can be used to override this default. */
#define FPCRE_LINK_SIZE 2

/* The value of MATCH_LIMIT_COUNT determines the number of times the internal
   match() function can be called during a single execution of pcre_exec().
   The limit exists in order to catch runaway regular expressions that take for
   ever to determine that they do not match. */
#define FPCRE_MATCH_LIMIT_COUNT 10000

/* The above limit applies to all calls of match(), whether or not they
   increase the recursion depth. In some environments it is desirable to limit
   the depth of recursive calls of match() more strictly, in order to restrict
   the maximum amount of real stack (or heap stack) that is used. The value of
   MATCH_LIMIT_RECURSION applies only to recursive calls of match(). To have any
   useful effect, it must be less than the value of MATCH_LIMIT_COUNT.*/
#define FPCRE_MATCH_LIMIT_RECURSION   FPCRE_MATCH_LIMIT_COUNT

/* PCRE uses recursive function calls to handle backtracking while matching.
   This can sometimes be a problem on systems that have stacks of limited size.
   The value of MATCH_MAX_REAL_RECURSE restricts the recursion depth that used
   the real stack. The recursive call greater than this value uses the heap stack
   that obtained from alloc() instead of the real stack. If the value is 0,
   the real stack isn't used by the recursive call. If the value is greater than
   the value of MATCH_LIMIT_RECURSION, all recursive calls use the real stack.
   By the actual survey, the size of real stack per one call is about 150 bytes
   and the size of heap stack per one call is used about 120 bytes. For more detail,
   see the comments and other stuff just above the match() function. */
#define FPCRE_MATCH_MAX_REAL_RECURSE 16

/* The value of COMPILE_LIMIT_BRACKETS determines the maximum number of capturing
   bracket in pattern. */
#define FPCRE_COMPILE_LIMIT_BRACKETS 1000

/* The above limit applies to all capturing brackes, whether or not they nested.
   In some environments it is desirable to limit the depth of recursive calls of
   compile_regex() more strictly, in order to restrict the maximum amount of real
   stack(or heap stack) that is used. The value of COMPILE_LIMIT_RECURSION applies
   only to recursive calls of compile_regex(). To have any useful effect, it must
   be less than the value of COMPILE_LIMIT_BRACKETS. */
#define FPCRE_COMPILE_LIMIT_RECURSION     FPCRE_COMPILE_LIMIT_BRACKETS

/* PCRE uses recursive function calls to handle nested capturing brackets while
   compiling. This can sometimes be a problem on systems that have stacks of limited
   size. The value of COMPILE_MAX_REAL_RECURSE restricts the recursion depth that
   used the real stack. The recursive call greater than this value uses the heap stack
   that obtained from alloc() instead of the real stack. If the value is 0,
   the real stack isn't used by the recursive call. If the value is greater than the
   value of COMPILE_LIMIT_RECURSION, all recursive calls use the real stack.
   By the actual survey, the size of real stack per one call is about 200 bytes
   and the size of heap stack per one call is used about 120 bytes. For more detail,
   see the comments and other stuff just above the compile_regex() function. */
#define FPCRE_COMPILE_MAX_REAL_RECURSE 16
