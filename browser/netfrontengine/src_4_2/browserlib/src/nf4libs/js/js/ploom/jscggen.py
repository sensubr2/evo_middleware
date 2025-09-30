# -*- indent-tabs-mode: nil -*-
# vim: set sw=4 et :

import sys
import re
import os
import StringIO
import datetime

# declaration

class SyntaxNodeHandler(object):

    def __init__(self, name, directives, codes, attrs):
        self.name = name
        self.directives = directives
        self.codes = codes
        self.attrs = attrs
        for i, code in enumerate(codes):
            code.index = i
            code.handler = self

        # self.debug_print()

    def vars(self):
        var_directives = filter(lambda x: x.spec[0] == "@var", self.directives)
        if var_directives:
            return reduce(lambda x, y: x + [ y.spec[1] ], var_directives, [])
        else:
            return []

    def attr(self, name):
        x = filter(lambda x: x[0] == name, self.attrs)
        if not x:
            return None
        return x[0][1:]

    def find_labeled_code(self, label):
        result = filter(lambda x: x.label == label, self.codes)
        assert len(result) <= 1, "Duplicate label"
        return result[0]

    def debug_print(self):
        print "Handler: %s" % (self.name)
        print "Attributes:"
        for x in self.attrs:
            print "    %s" % (x)
        print "Directives:"
        for x in self.directives:
            print "    %s" % (x.spec)
        print "Codes:"
        for i, x in enumerate(self.codes):
            print "  %d" % (i)
            print "    label: %s" % (x.label)
            if x.for_statement:
                print "    for_statement: do_enumerate=%s base=%s sel=%s" % (x.for_statement.do_enumerate, x.for_statement.base_node, x.for_statement.node_selector)
                print "                   call_handler=%s call_alternative=%s call_args=%s" % (x.for_statement.call_handler, x.for_statement.call_alternative, x.for_statement.call_args)
            else:
                print "    for_statement: None"
            print "    code:"
            print x.code_body

class HandlerDirective(object):

    def __init__(self, spec):
        self.spec = spec

class HandlerCode(object):

    def __init__(self, code_body, code_body_lineno, for_statement, label):
        self.code_body = code_body
        self.code_body_lineno = code_body_lineno;
        self.for_statement = for_statement
        self.label = label
        self.index = -1
        self.handler = None
        self.needs_return = True

    def function_name(self, suffix = ""):
        return "jsFCodeGen_%s_%02d%s" % (self.handler.name, self.index, suffix)

    def scope(self, suffix = ""):
        if self.function_name(suffix).endswith("_00") and self.handler.attr("alternative") == None:
            return ""
        else:
            return "static"

    def prototype(self, suffix = ""):
        return "%s sii_bool %s(jsFCodeGen *self, jsFCodeGenHandler *in_h, jsFSyntaxTree *in_tree, jsFSyntaxNode *in_node)" % (self.scope(suffix), self.function_name(suffix))

class ForStatement(object):

    def __init__(self, do_enumerate, base_node, node_selector):
        self.do_enumerate = do_enumerate
        self.base_node = base_node
        self.node_selector = node_selector
        self.call_handler = None
        self.call_alternative = None

# parsing process

lineno = 0

def parse(infile):
    global lineno
    handlers = []
    dispatch_tables = []
    code_fragments = []
    for line in infile:
        lineno += 1
        line = line.rstrip()
        mo = re.match(r"^/\*\*\s+(\w+)", line)
        if mo:
            directive = mo.group(1)
            if directive == "handler":
                handlers.append(parse_handler(infile))
            elif directive == "table":
                dispatch_tables.append(parse_dispatch_table(infile))
            elif directive == "code":
                code_fragments.append(parse_code_fragment(infile))
            else:
                assert False
    return handlers, dispatch_tables, code_fragments

def parse_handler(infile):
    global lineno
    handler_name, attr_string_list = parse_handler_metadata(infile)
    # print handler_name, attr_string_list
    attrs = [ re.split(r"\s+", attr_string) for attr_string in attr_string_list ]
    skip_to_handler_code(infile)
    handler_codes = []
    handler_directives = []
    brace_depth = 1
    label = ""
    for line in infile:
        lineno += 1
        line_orig = line
        line = line.rstrip()
        num_brace_open = len(re.findall(r"{", line))
        num_brace_close = len(re.findall(r"}", line))
        if brace_depth == 1:
            if num_brace_open == 1:
                mo = re.match(r"^\s*(@for\b.*){", line)
                if mo:
                    for_statement = parse_for_statement(mo.group(1))
                    code_body = []
                    code_body_lineno = []
                else:
                    mo = re.match(r"^(\s*)", line)
                    for_statement = None
                    code_body_str = ""
                    code_body_lineno_n = lineno + 1
                    leader = mo.group(1) + "    "
            else:
                mo = re.match(r"^\s*(@.*);", line)
                if mo:
                    handler_directives.append(parse_directive(mo.group(1)))
                else:
                    mo = re.match(r"^\s*(\w+):", line)
                    if mo:
                        label = mo.group(1)
        elif brace_depth == 2:
            if num_brace_close == 1:
                if not for_statement:
                    code_body = code_body_str
                    code_body_lineno = code_body_lineno_n
                else:
                    assert type(code_body) == type([])
                    assert len(code_body) == 1 or len(code_body) == 2
                    if len(code_body) == 1:
                        code_body.append("")
                        code_body_lineno.append(-1)
                handler_codes.append(HandlerCode(code_body, code_body_lineno, for_statement, label))
                label = ""
            elif for_statement and num_brace_open == 1:
                mo = re.match(r"^(\s*)", line)
                code_body_str = ""
                code_body_lineno_n = lineno + 1
                leader = mo.group(1) + "    "
            elif for_statement:
                mo = re.match(r"^\s*(@\w+)\b(.*);", line)
                if mo:
                    directive = mo.group(1)
                    arg_string = mo.group(2).strip()
                    if directive == "@call_handler" or directive == "@call_alternative":
                        assert type(code_body) == type([])
                        assert len(code_body) == 0 or len(code_body) == 1
                        if len(code_body) == 0:
                            code_body.append("")
                            code_body_lineno.append(-1)
                        for_statement.call_args = parse_call_arg(arg_string)
                        if directive == "@call_alternative":
                            for_statement.call_alternative = qualified_handler_name(for_statement.call_args[0])
                        else:
                            if for_statement.call_args[0]:
                                for_statement.call_handler = for_statement.call_args[0]
                            else:
                                for_statement.call_handler = "Default"
                    else:
                        assert False, "unknown directive %s" % (directive)
            else:
                code_body_str += re.sub(r"^%s" % (leader), "", line_orig)
        elif brace_depth == 3:
            if for_statement and num_brace_close == 1:
                code_body.append(code_body_str)
                code_body_lineno.append(code_body_lineno_n)
                assert len(code_body) == 1 or len(code_body) == 2
            else:
                code_body_str += re.sub(r"^%s" % (leader), "", line_orig)
        else:
            code_body_str += re.sub(r"^%s" % (leader), "", line_orig)
        brace_depth += num_brace_open - num_brace_close
        if brace_depth == 0:
            node_handler = SyntaxNodeHandler(handler_name, handler_directives, handler_codes, attrs)
            break
    return node_handler

def parse_handler_metadata(infile):
    global lineno
    for line in infile:
        lineno += 1
        line = line.rstrip()
        match = re.search(r"[^ \t*].+", line)
        if match:
            spec_string = match.group().strip()
            break
    attr_string_list = []
    for line in infile:
        lineno += 1
        line = line.rstrip()
        if re.match(r"^\s*\*+/", line):
            break
        match = re.search(r"[^ *].+", line)
        if match:
            attr_string_list.append(match.group().strip())
    return (spec_string, attr_string_list)

def skip_to_handler_code(infile):
    global lineno
    for line in infile:
        lineno += 1
        line = line.rstrip()
        if re.match(r"^\s*{", line):
            break

def parse_directive(spec):
    mo = re.match(r"^(@\w+)\b(.*)$", spec)
    if mo:
        name = mo.group(1)
        arg_string = mo.group(2).strip()
        if name == "@var":
            mo = re.match(r"^<(.+)>\s*(.+)", arg_string)
            assert mo
            return HandlerDirective([name, [mo.group(1).strip(), mo.group(2)]])
        else:
            assert False, "Unknown directive %s" % (name)

def parse_for_statement(spec):
    spec = spec.strip()
    mo = re.match(r"@for\s+(.*)\((.+)\)", spec)
    do_enumerate = (mo.group(1).strip() == "enumerate")
    x = re.split(r"/", mo.group(2).strip())
    base_node = x[0]
    if len(x) == 1:
        selector = ""
    else:
        assert len(x) == 2
        selector = "/" + x[1]
    return ForStatement(do_enumerate, base_node, selector)

def parse_dispatch_table(infile):
    global lineno
    handler_name, attr_string_list = parse_handler_metadata(infile)
    skip_to_handler_code(infile)
    dict = {}
    for line in infile:
        lineno += 1
        line = line.rstrip()
        if re.match(r"^\s*}\s*$", line):
            break
        args = map(lambda x: x.strip(), re.split(r"->", line))
        assert len(args) == 2
        args[1] = re.sub(r",$", "", args[1])
        dict[args[0]] = args[1]
    return [ handler_name, dict ]

def parse_code_fragment(infile):
    global lineno
    skip_to_handler_code(infile)
    code_body = ""
    code_body_lineno = lineno + 1
    brace_depth = 1
    for line in infile:
        lineno += 1
        line_orig = line
        line = line.rstrip()
        num_brace_open = len(re.findall(r"{", line))
        num_brace_close = len(re.findall(r"}", line))
        brace_depth += num_brace_open - num_brace_close
        if brace_depth == 0:
            break
        code_body += re.sub(r"^    ", "", line_orig)
    return [ code_body, code_body_lineno ]

def parse_call_arg(s):
    bs = re.split(r"\s*=>\s*", s)
    if len(bs) == 1:
        param_out = None
    else:
        assert len(bs) == 2
        param_out = bs[1]
    cs = re.split(r"\s*<=\s*", bs[0])
    if len(cs) == 1:
        param_in = None
    else:
        assert len(cs) == 2
        param_in = cs[1]
    if param_out:
        ds = re.split(r"\s*,\s*", param_out)
        param_out = []
        for d in ds:
            mo = re.match(r"VAR->(.+)", d)
            if mo:
                param_out.append(["VAR", mo.group(1)])
            else:
                mo = re.match(r"<([^>]+)>\s*(\S+)", d)
                assert mo
                param_out.append(["TYPE", mo.group(1), mo.group(2)])
    return [ cs[0], param_out, param_in ]

# codegen process

class Out(object):

    def __init__(self, out, path):
        self.lineno = 1
        self.out = out
        self.path = path
        self.line_buffer = ""

    def __del__(self):
        assert not self.line_buffer

    def write(self, s, indent = 0):
        s = self.line_buffer + s
        fh = StringIO.StringIO(s)
        for line in fh:
            if not line or line[-1] != "\n":
                self.line_buffer = line
                return
            self.lineno += 1
            mo = re.match(r"^\s*(#.*)$", line)
            if mo:
                self.out.write("%s\n" % (mo.group(1)))
            elif re.match(r"^\s*$", line):
                self.out.write("\n")
            else:
                self.out.write("    " * indent)
                self.out.write("%s" % (line))
        self.line_buffer = ""

    def writeln(self, s, indent = 0):
        self.write(s + "\n", indent)

    def write_line_directive(self, path, lineno):
        self.writeln('//#line %d "%s"' % (lineno, "../%s/%s" % (os.path.basename(os.path.dirname(path)), os.path.basename(path))))

    def write_self_line_directive(self):
        self.writeln('//#line %d "%s"' % (self.lineno + 1, "../%s/%s" % (os.path.basename(os.path.dirname(self.path)), os.path.basename(self.path))))

def gen_copyright(out):
    out.writeln("""/*
 *  Copyright(c) 2009-%s ACCESS CO., LTD. All rights reserved.
 */""" % (datetime.date.today().strftime("%Y")))
def gen_headers(out):
    out.writeln("\n#include <sii/js.h>\n") 

def gen_prologue(out):
    out.writeln('#include <sii/js.h>')
    out.writeln('#include "js/js_private.h"')
    out.writeln('')
    out.writeln('#ifdef STB_PATCHES_230')
    out.writeln('sii_double jsFSyntaxNode_NumberValue_unaligned(jsFSyntaxNode* self)')
    out.writeln('{')
    out.writeln('  sii_double ret;')
    out.writeln('  SII_PEEK_DOUBLE(ret, (sii_down_cast(jsFSyntaxTokenNumber *, (self)->fNodeValue)->fNumberValue));')
    out.writeln('  return ret;')
    out.writeln('}')
    out.writeln('')
    out.writeln('#endif')
    out.writeln('')

def gen_codegen(handlers, dispatch_tables, code_fragments, cgspec_filename, out, path, out_h, path_h):
    out = Out(out, path)
    out.writeln("/* vim: set ft=c et ts=4 sw=4 sts=4 : */")
    gen_copyright(out)
    gen_prologue(out)
    out_h = Out(out_h, path_h)
    out_h.writeln("/* vim: set ft=c et ts=4 sw=4 sts=4 : */")
    gen_copyright(out_h)
    for code_fragment in code_fragments:
        out.write_line_directive(cgspec_filename, code_fragment[1])
        out.writeln(translate_code(None, code_fragment[0]))
        out.write_self_line_directive()
    for handler in handlers:
        for code in handler.codes:
            if code.scope() == "static":
                out.writeln("%s;" % (code.prototype()))
            else:
                out_h.writeln("%s;" % (code.prototype()))
            if code.for_statement:
                if code.code_body[0]:
                    out.writeln("%s;" % (code.prototype("_preiter")))
                out.writeln("%s;" % (code.prototype("_postiter")))
    for dispatch_table in dispatch_tables:
        out.writeln("%s {" % (qualified_call_function_prototype(dispatch_table[0])))
        out.writeln("    jsFCodeGenHandlerProc handler;")
        out.writeln("")
        out.writeln("    switch (in_node->fNodeType) {")
        for key, value in dispatch_table[1].iteritems():
            if key == "*":
                out.writeln("    default: handler = %s; break;" % (qualified_handler_name(value)))
            else:
                out.writeln("    case %s: handler = %s; break;" % (qualified_type_name(key), qualified_handler_name(value)))
        if "*" not in dispatch_table[1]:
            out.writeln("    default: SII_ASSERT(sii_false); handler = sii_nil; /* Dummy assignment to avoid a compiler warning. */")
        out.writeln("    }")
        out.writeln("    jsFCodeGen_Call(self, handler, in_node, in_coroutine);")
        out.writeln("}")
    for handler in handlers:
        first = True
        for code, code_next in zip(handler.codes, handler.codes[1:] + [ None ]):
            if not code.for_statement:
                out.writeln("%s" % (code.prototype()))
                out.writeln("{")
                if not can_omit_local_decl(handler, code, code.code_body):
                    out.writeln("    %s" % (local_variable_decl(handler.vars())))
                if first and handler.attr("assert_num_children"):
                    out_assert_num_children(out, handler.attr("assert_num_children"))
                out.writeln("    {")
                if code.code_body_lineno != -1:
                    out.write_line_directive(cgspec_filename, code.code_body_lineno)
                out.write(translate_code(code, code.code_body), 2)
                if code.code_body_lineno != -1:
                    out.write_self_line_directive()
                out.writeln("    }")
                if code.needs_return:
                    out_jump_next_or_return(out, code_next)
                    out.writeln("    return sii_true;")
                out.writeln("}")
                first = False
            elif code.for_statement.node_selector == "/[*]" or code.for_statement.node_selector == "/[+]" or code.for_statement.base_node == "@rest":
                out.writeln("%s" % (code.prototype()))
                out.writeln("{")
                if not can_omit_local_decl(handler, code, None):
                    out.writeln("    %s" % (local_variable_decl(handler.vars())))
                if first and handler.attr("assert_num_children"):
                    out_assert_num_children(out, handler.attr("assert_num_children"))
                if code.for_statement.base_node == "@rest":
                    assert code.for_statement.node_selector == ""
                    out.writeln("    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);")
                else:
                    out.writeln("    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (%s));" % (code.for_statement.base_node))
                if code.for_statement.do_enumerate:
                    out.writeln("    in_h->fEnumerator = 0;")
                if code.for_statement.node_selector == "/[*]" or code.for_statement.base_node == "@rest":
                    out_call_loop_again_or_exit(out, 1, code, code_next)
                elif code.for_statement.node_selector == "/[+]":
                    if code.code_body[0]:
                        out.writeln("    jsFCodeGen_Jump(self, %s);" % (code.function_name("_preiter")))
                    else:
                        out_call_and_jump_to_postiter(out, 2, code)
                else:
                    assert False
                out.writeln("    return sii_true;")
                out.writeln("}")
                if code.code_body[0]:
                    out_preiter_function(out, handler, code, cgspec_filename)
                out.writeln("%s" % (code.prototype("_postiter")))
                out.writeln("{")
                if not can_omit_local_decl_in_postiter(handler, code, code.code_body[1]):
                    out.writeln("    %s" % (local_variable_decl(handler.vars())))
                out.writeln("    {")
                if code.for_statement.call_args[1]:
                    out_assign_returned_values(out, handler, code.for_statement)
                if code.code_body_lineno[1] != -1:
                    out.write_line_directive(cgspec_filename, code.code_body_lineno[1])
                out.write(translate_code(code, code.code_body[1]), 2)
                if code.code_body_lineno[1] != -1:
                    out.write_self_line_directive()
                out.writeln("    }")
                out.writeln("    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);")
                if code.for_statement.do_enumerate:
                    out.writeln("    in_h->fEnumerator += 1;")
                out_call_loop_again_or_exit(out, 1, code, code_next)
                out.writeln("    return sii_true;")
                out.writeln("}")
                first = False
            elif code.for_statement.node_selector == "" or re.match(r"^/\[[0-9]+\]$", code.for_statement.node_selector):
                out.writeln("%s" % (code.prototype()))
                out.writeln("{")
                if not can_omit_local_decl(handler, code, code.for_statement.base_node):
                    out.writeln("    %s" % (local_variable_decl(handler.vars())))
                    out.writeln("")
                if first and handler.attr("assert_num_children"):
                    out_assert_num_children(out, handler.attr("assert_num_children"))
                if code.for_statement.node_selector == "":
                    if code.for_statement.base_node == "@next":
                        out.writeln("    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);")
                    else:
                        out.writeln("    in_h->fIterator = (%s);" % (code.for_statement.base_node))
                else:
                    mo = re.match(r"^/\[([0-9]+)\]$", code.for_statement.node_selector)
                    out.writeln("    in_h->fIterator = jsFSyntaxTree_FirstChild(in_tree, (%s));" % (code.for_statement.base_node))
                    assert mo
                    for i in range(int(mo.group(1))):
                        out.writeln("    in_h->fIterator = jsFSyntaxTree_Next(in_tree, in_h->fIterator);")
                if code.code_body[0]:
                    out.writeln("    jsFCodeGen_Jump(self, %s);" % (code.function_name("_preiter")))
                else:
                    out_call_and_jump_to_postiter(out, 1, code)
                out.writeln("    return sii_true;")
                out.writeln("}")
                if code.code_body[0]:
                    out_preiter_function(out, handler, code, cgspec_filename)
                out.writeln("%s" % (code.prototype("_postiter")))
                out.writeln("{")
                if not can_omit_local_decl_in_postiter(handler, code, code.code_body[1]):
                    out.writeln("    %s" % (local_variable_decl(handler.vars())))
                out.writeln("    {")
                if code.for_statement.call_args[1]:
                    out_assign_returned_values(out, handler, code.for_statement)
                if code.code_body_lineno[1] != -1:
                    out.write_line_directive(cgspec_filename, code.code_body_lineno[1])
                out.write(translate_code(code, code.code_body[1]), 2)
                if code.code_body_lineno[1] != -1:
                    out.write_self_line_directive()
                out.writeln("    }")
                if code.needs_return:
                    out_jump_next_or_return(out, code_next)
                    out.writeln("    return sii_true;")
                out.writeln("}")
                first = False
            else:
                assert False

def translate_code(code, code_body):
    result = []
    for line in re.split(r"\n", code_body):
        mo = re.match(r"^(\s*)(@\w+)\s*(.*);", line)
        if mo:
            leader = mo.group(1)
            directive = mo.group(2)
            args_string = mo.group(3).strip()
            if directive == "@return":
                if args_string:
                    args = re.split(r"\$", args_string)
                    args = map(lambda x: x.strip(), args)
                    result.append("%s{" % (leader))
                    if len(args) == 1:
                        result[-1] += (" jsFCodeGen_Return(self, sii_reint_cast(sii_opaque, (%s)));" % (args[0]))
                    elif len(args) == 2:
                        result[-1] += (" jsFCodeGen_Return2(self, sii_reint_cast(sii_opaque, (%s)), sii_reint_cast(sii_opaque, (%s)));" % (args[0], args[1]))
                    elif len(args) == 3:
                        result[-1] += (" jsFCodeGen_Return3(self, sii_reint_cast(sii_opaque, (%s)), sii_reint_cast(sii_opaque, (%s)), sii_reint_cast(sii_opaque, (%s)));" % (args[0], args[1], args[2]))
                    else:
                        assert len(args) == 4
                        result[-1] += (" jsFCodeGen_Return4(self, sii_reint_cast(sii_opaque, (%s)), sii_reint_cast(sii_opaque, (%s)), sii_reint_cast(sii_opaque, (%s)), sii_reint_cast(sii_opaque, (%s)));" % (args[0], args[1], args[2], args[3]))
                    result[-1] += " return sii_true; }"
                else:
                    result.append("%s{ jsFCodeGen_Return(self, 0); return sii_true; }" % (leader))
            elif directive == "@goto":
                dest_code = code.handler.find_labeled_code(args_string)
                assert dest_code
                result.append("%s{ jsFCodeGen_Jump(self, %s); return sii_true; }" % (leader, dest_code.function_name()))
            elif directive == "@jump":
                result.append("%s{ jsFCodeGen_Jump(self, %s); return sii_true; }" % (leader, qualified_handler_name(args_string)))
            elif directive == "@vmcode":
                args = map(lambda x: x.strip(), re.split(r"\$", args_string))
                result.append("#ifdef SII_CONFIG_JS_DEBUG")
                result.append("%sif (!jsFCodeBuffer_Write%s(self->fCurrentCodeBuffer, self->fState, in_node" % (leader, args[0]))
                for a in args[1:]:
                    result[-1] += ", (%s)" % (a)
                result[-1] += "))"
                result[-1] += " return sii_false;"
                result.append("#else /*SII_CONFIG_JS_DEBUG*/")
                result.append("%sif (!jsFCodeBuffer_Write%s(self->fCurrentCodeBuffer, self->fState" % (leader, args[0]))
                for a in args[1:]:
                    result[-1] += ", (%s)" % (a)
                result[-1] += "))"
                result[-1] += " return sii_false;"
                result.append("#endif /*SII_CONFIG_JS_DEBUG*/")
            elif directive == "@vmcode_to":
                args = map(lambda x: x.strip(), re.split(r"\$", args_string))
                result.append("#ifdef SII_CONFIG_JS_DEBUG")
                result.append("%sif (!jsFCodeBuffer_Write%s(&(%s)->fCodeBuffer, self->fState, in_node" % (leader, args[1], args[0]))
                for a in args[2:]:
                    result[-1] += ", (%s)" % (a)
                result[-1] += "))"
                result[-1] += " return sii_false;"
                result.append("#else /*SII_CONFIG_JS_DEBUG*/")
                result.append("%sif (!jsFCodeBuffer_Write%s(&(%s)->fCodeBuffer, self->fState" % (leader, args[1], args[0]))
                for a in args[2:]:
                    result[-1] += ", (%s)" % (a)
                result[-1] += "))"
                result[-1] += " return sii_false;"
                result.append("#endif /*SII_CONFIG_JS_DEBUG*/")
            elif directive == "@alloc_varslot":
                rvalue, lvalue = re.split(r"\s*=>\s*", args_string)
                assert lvalue and not rvalue
                result.append("%s{ (%s) = jsFCodeGen_AllocVarSlot(self); }" % (leader, lvalue))
            elif directive == "@free_varslot":
                result.append("%s{ jsFCodeGen_FreeVarSlot(self, (%s)); }" % (leader, args_string))
            elif directive == "@realloc_varslot":
                rvalue, lvalue = re.split(r"\s*=>\s*", args_string)
                assert lvalue and not rvalue
                result.append("%s{ jsFCodeGen_FreeVarSlot(self, (%s)); (%s) = jsFCodeGen_AllocVarSlot(self); }" % (leader, lvalue, lvalue))
            elif re.match(r"@new_const_(identifier|string|number|reg_exp)$", directive):
                mo = re.match(r"@new_const_([a-z_]+)$", directive)
                rvalue, lvalue = re.split(r"\s*=>\s*", args_string)
                assert lvalue and rvalue
                funcname = mo.group(1).capitalize()
                funcname = "".join(map(lambda x: x.capitalize(), re.split(r"_", mo.group(1))))
                if funcname == "Regexp": funcname = "RegExp"
                result.append("%s{ (%s) = jsFCellLambda_AppendConst%s(self->fCurrentLambda, self->fState, (%s)); if ((%s) == -1) return sii_false; }" % (leader, lvalue, funcname, rvalue, lvalue))
            elif re.match(r"@new_const_(lambda|bool)$", directive):
                mo = re.match(r"@new_const_([a-z]+)$", directive)
                rvalue, lvalue = re.split(r"\s*=>\s*", args_string)
                assert lvalue and rvalue
                funcname = mo.group(1).capitalize()
                result.append("%s{ (%s) = jsFCellLambda_AppendConst%s(self->fCurrentLambda, self->fState, (%s)); if ((%s) == -1) return sii_false; }" % (leader, lvalue, funcname, rvalue, lvalue))
            elif re.match(r"@new_const_(null)$", directive):
                mo = re.match(r"@new_const_([a-z]+)$", directive)
                rvalue, lvalue = re.split(r"\s*=>\s*", args_string)
                assert lvalue and not rvalue
                funcname = mo.group(1).capitalize()
                result.append("%s{ (%s) = jsFCellLambda_AppendConst%s(self->fCurrentLambda, self->fState); if ((%s) == -1) return sii_false; }" % (leader, lvalue, funcname, lvalue))
            elif directive == "@get_vm_pc":
                rvalue, lvalue = re.split(r"\s*=>\s*", args_string)
                assert lvalue and not rvalue
                result.append("%s{ (%s) = jsFCodeBuffer_CurrentLength(self->fCurrentCodeBuffer); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer);}" % (leader, lvalue))
            elif directive == "@get_last_pc":
                rvalue, lvalue = re.split(r"\s*=>\s*", args_string)
                assert lvalue and not rvalue
                result.append("%s{ (%s) = jsFCodeBuffer_GetLastPC(self->fCurrentCodeBuffer, 0); }" % (leader, lvalue))
            elif directive == "@find_local_var":
                rvalue, lvalue = re.split(r"\s*=>\s*", args_string)
                assert lvalue and rvalue
                result.append("%s{ (%s) = jsFCodeGen_FindLocalVariable(self, (%s)); }" % (leader, lvalue, rvalue))
            elif directive == "@load_to_temporary_varslot":
                result.append("%s{ if (!jsFCodeGen_LoadToTemporaryVarSlot(self, &(%s))){ return sii_false; }}" % (leader, args_string))
            elif directive == "@set_jump_dest_at":
                args = map(lambda x: x.strip(), re.split(r"\$", args_string))
                assert len(args) == 2
                result.append("%s{ jsFCodeBuffer_SetOperandAt(self->fCurrentCodeBuffer, (%s), 0, (%s)); }" % (leader, args[0], args[1]))
            elif directive == "@jump_dest_at":
                rvalue, lvalue = re.split(r"\s*=>\s*", args_string)
                assert lvalue and rvalue
                result.append("%s{ (%s) = jsFCodeBuffer_OperandAt(self->fCurrentCodeBuffer, (%s), 0); }" % (leader, lvalue, rvalue))
            elif directive == "@push_label_for_loop":
                args = map(lambda x: x.strip(), re.split(r"\$", args_string))
                assert len(args) == 1
                result.append("%s{ if (!jsFCodeGen_PushLabelForLoop(self, in_tree, (%s))) return sii_false; }" % (leader, args[0]))
            elif directive == "@push_label_for_labeled":
                rvalue, lvalue = re.split(r"\s*=>\s*", args_string)
                assert lvalue and rvalue
                args = map(lambda x: x.strip(), re.split(r"\$", rvalue))
                assert len(args) == 1
                result.append("%s{ if (!jsFLabelStack_PushLabeled(&self->fCurrentCodeGenFrame->fLabelStack, self->fState, (%s), &(%s))) return sii_false; }" % (leader, args[0], lvalue))
            elif directive == "@push_label_for_switch":
                result.append("%s{ if (!jsFLabelStack_PushSwitch(&self->fCurrentCodeGenFrame->fLabelStack, self->fState)) return sii_false; }" % (leader))
            elif directive == "@push_label_for_try_catch":
                args = map(lambda x: x.strip(), re.split(r"\$", args_string))
                assert len(args) == 3
                result.append("%s{ if (!jsFLabelStack_PushTryCatch(&self->fCurrentCodeGenFrame->fLabelStack, self->fState, (%s), (%s), (%s))) return sii_false; }" % (leader, args[0], args[1], args[2]))
            elif directive == "@push_label_for_catch":
                result.append("%s{ if (!jsFLabelStack_PushCatch(&self->fCurrentCodeGenFrame->fLabelStack, self->fState)) return sii_false; }" % (leader))
            elif directive == "@push_label_for_with":
                result.append("%s{ if (!jsFLabelStack_PushWith(&self->fCurrentCodeGenFrame->fLabelStack, self->fState)) return sii_false; }" % (leader))
            elif directive == "@pop_label":
                result.append("%s{ jsFCodeGen_PopLabelStack(self); }" % (leader))
            elif directive == "@push_label":
                args = map(lambda x: x.strip(), re.split(r"\$", args_string))
                assert len(args) == 2
                assert args[1] == "for_loop" or args[1] == "for_nonloop"
                result.append("%s{ if (!jsFLabelStack_Push(&self->fCurrentCodeGenFrame->fLabelStack, self->fState, (%s), (%s))) return sii_false; }" % (leader, args[0], "sii_true" if args[1] == "for_nonloop" else "sii_false"))
            elif directive == "@top_op_label_stack":
                rvalue, lvalue = re.split(r"\s*=>\s*", args_string)
                assert lvalue and not rvalue
                result.append("%s{ (%s) = jsFLabelStack_Top(&self->fCurrentCodeGenFrame->fLabelStack); }" % (leader, lvalue))
            elif directive == "@find_label":
                rvalue, lvalue = re.split(r"\s*=>\s*", args_string)
                assert lvalue and rvalue
                args = map(lambda x: x.strip(), re.split(r"\$", rvalue))
                assert len(args) == 2
                assert args[1] == "for_break" or args[1] == "for_continue"
                if args[1] == "for_continue":
                    result.append("%s{ (%s) = jsFLabelStack_FindForContinue(&self->fCurrentCodeGenFrame->fLabelStack, (%s)); }" % (leader, lvalue, args[0]))
                else:
                    result.append("%s{ (%s) = jsFLabelStack_FindForBreak(&self->fCurrentCodeGenFrame->fLabelStack, (%s)); }" % (leader, lvalue, args[0]))
            elif directive == "@continues_join_here":
                result.append("%s{ jsFCodeGen_ContinuesJoinHere(self); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer); }" % (leader))
            elif directive == "@finally_calls_join_here":
                result.append("%s{ jsFCodeGen_FinallyCallsJoinHere(self); jsFCodeBuffer_ResetLastPCBuffer(self->fCurrentCodeBuffer); }" % (leader))
            elif directive == "@return_compile_error":
                args = map(lambda x: x.strip(), re.split(r"\$", args_string))
                assert len(args) == 2 or len(args) == 3
                labelname = "sii_nil"
                if len(args) == 3:
                    labelname = args[2]
                result.append("%s{ jsFCodeGen_SetLastError(self, jsFCodeGen_E_%s, SII_VCID_JSERRMSGID_%s, %s); return sii_false; }" % (leader, args[0], args[1], labelname))
            elif directive == "@suppress_return_insertion":
                code.needs_return = False
            else:
                assert False, "Unknown directive %s" % directive
        else:
            result.append(line)
    return "\n".join(result) 

def local_variable_decl(vars):
    result = [ "struct {" ]
    result.extend( [ "%s %s;" % (x[0], x[1]) for x in vars ] )
    result.append("} *VAR = sii_reint_cast(void *, in_h->fHandlerVariables);")
    return " ".join(result)

def qualified_handler_name(name):
    return "jsFCodeGen_%s_00" % (name)

def qualified_type_name(name):
    return "jsFSyntaxNode_TYPE_%s" % (name)

def qualified_call_function_name(name):
    return "jsFCodeGen_Call%s" % (name)

def qualified_call_function_prototype(name):
    return "static void %s(jsFCodeGen *self, jsFSyntaxNode *in_node, jsFCodeGenHandlerProc in_coroutine)" % (qualified_call_function_name(name))

def out_call_and_jump_to_postiter(out, indent, code):
    if code.for_statement.call_args[2]:
        out.writeln("self->fNextToDoParamInt = (%s);" % (code.for_statement.call_args[2]), indent)
    else:
        out.writeln("SII_D(self->fNextToDoParamInt = (sii_int)0xFDFDFDFD);", indent)
    if code.for_statement.call_alternative:
        out.writeln("jsFCodeGen_Call(self, %s, in_h->fIterator, %s);" % (code.for_statement.call_alternative, code.function_name("_postiter")), indent)
    else:
        out.writeln("%s(self, in_h->fIterator, %s);" % (qualified_call_function_name(code.for_statement.call_handler), code.function_name("_postiter")), indent)

def out_call_loop_again_or_exit(out, indent, code, code_next):
    out.writeln("if (in_h->fIterator) {", indent)
    if code.code_body[0]:
        out.writeln("    jsFCodeGen_Jump(self, %s);" % (code.function_name("_preiter")), indent)
    else:
        out_call_and_jump_to_postiter(out, indent + 1, code)
    out.writeln("} else {", indent)
    out_jump_next_or_return(out, code_next, indent + 1)
    out.writeln("}", indent)

def out_preiter_function(out, handler, code, cgspec_filename):
    out.writeln("%s" % (code.prototype("_preiter")))
    out.writeln("{")
    if not can_omit_local_decl(handler, code, code.code_body[0]):
        out.writeln("    %s" % (local_variable_decl(handler.vars())))
    out.writeln("    {")
    if code.code_body_lineno[0] != -1:
        out.write_line_directive(cgspec_filename, code.code_body_lineno[0])
    out.write(translate_code(code, code.code_body[0]), 2)
    if code.code_body_lineno[0] != -1:
        out.write_self_line_directive()
    out.writeln("    }")
    out_call_and_jump_to_postiter(out, 1, code)
    out.writeln("    return sii_true;")
    out.writeln("}")

def out_jump_next_or_return(out, code_next, indent=1):
    if code_next:
        out.writeln("jsFCodeGen_Jump(self, %s);" % (code_next.function_name()), indent)
    else:
        out.writeln("jsFCodeGen_Return(self, 0);", indent)

def out_assert_num_children(out, param, indent=1):
    if param[0] == "+":
        out.writeln("SII_ASSERT(jsFSyntaxTree_CountChildren(in_tree, in_node) > 0);", indent);
    else:
        list = []
        for x in param:
            list.append("jsFSyntaxTree_CountChildren(in_tree, in_node) == %d" % (int(x)))
        out.writeln("SII_ASSERT(%s);" % (" || ".join(list)), indent)

def out_assign_returned_values(out, handler, for_statement, indent=2):
    for i, returned_value in enumerate(for_statement.call_args[1]):
        if returned_value[0] == "TYPE":
            out.writeln("%s %s = sii_reint_cast(%s, self->fLastCallResult[%d]);" % (returned_value[1], returned_value[2], returned_value[1], i), indent)
    vars = handler.vars()
    for i, returned_value in enumerate(for_statement.call_args[1]):
        if returned_value[0] == "VAR":
            type = filter(lambda x: x[1] == returned_value[1], vars)[0][0]
            out.writeln("VAR->%s = sii_reint_cast(%s, self->fLastCallResult[%d]);" % (returned_value[1], type, i), indent)

def can_omit_local_decl(handler, code, code_body):
    if not handler.vars():
        return True
    if code_body and re.search(r"\bVAR\b", code_body):
        return False
    if code.for_statement and code.for_statement.call_args[2] and re.search(r"\bVAR\b", code.for_statement.call_args[2]):
        return False
    return True

def can_omit_local_decl_in_postiter(handler, code, code_body):
    if not handler.vars():
        return True
    if re.search(r"\bVAR\b", code_body):
        return False
    if code.for_statement.call_args[1] and filter(lambda x: x[0] == "VAR", code.for_statement.call_args[1]):
        return False
    if code.for_statement.call_args[2] and re.search(r"\bVAR\b", code.for_statement.call_args[2]):
        return False
    return True

# driver

def main(*argv):
    if len(argv) != 2:
        sys.exit(2)
    cgspec_filename = argv[1]
    cg_c_filename = "%s/sii_js_interp_codegen_handler.c" % ( os.path.dirname(cgspec_filename) )
    cg_h_filename = "%s/../include/sii/jscodegen.h" % ( os.path.dirname(cgspec_filename) )
    cgspec = open(cgspec_filename)
    c = open(cg_c_filename, "wt")
    h = open(cg_h_filename, "wt")
    try:
        handlers, dispatch_tables, code_fragments = parse(cgspec)
        gen_codegen(handlers, dispatch_tables, code_fragments, cgspec_filename, c, cg_c_filename, h, cg_h_filename)
    finally:
        cgspec.close()

if __name__ == "__main__":
    main(*sys.argv)

