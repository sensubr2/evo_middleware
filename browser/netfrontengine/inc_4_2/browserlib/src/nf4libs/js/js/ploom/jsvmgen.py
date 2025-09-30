# -*- indent-tabs-mode: nil -*-
# vim: set sw=4 et :

from sys import exit,argv
import re
import os
import datetime
from StringIO import StringIO

# Instruction operand type table

OPRAND_TABLE = {
    "i":  ["I",  "sii_int",  "Integer",  "i"],
    "k":  ["K",  "sii_int",  "Constant", "k"],
    "b":  ["B",  "sii_bool", "Boolean",  "b"],
    "l":  ["L",  "sii_int",  "GlobalVar","index"],
    "w":  ["W",  "sii_word", "ArrayIndex","w"],
    "sp": ["SP", "sii_int",  "SP",       "sp"],
    "pc": ["PC", "sii_int",  "PC",       "pc"],
    "s":  ["V",  "sii_int",  "VarSlot",  "s"],
    }

# Utility

class VMSpecFile(file):
    lineno = 0
    def next(self):
        self.lineno += 1
        return super(VMSpecFile, self).next()

class CodeFile(file):
    lineno = 0
    linebuffer = ""

    def write(self, s, indent = 0):
        self.linebuffer += s
        for line in self.linebuffer.splitlines(True):
            if line.endswith("\n"):
                self.lineno += 1
            else:
                self.linebuffer = line
                return
            if line.lstrip().startswith("#"):
                super(CodeFile, self).write(line.lstrip())
            elif line.strip() == "":
                super(CodeFile, self).write("\n")
            else:
                super(CodeFile, self).write("%s%s" % ("    " * indent, line))
        self.linebuffer = ""
        return

    def writeln(self, s, indent = 0):
        self.write(s + "\n", indent)

    def write_line_directive(self, path, lineno):
        self.writeln('#line %d "%s"' % (lineno, "../%s/%s" % (os.path.basename(os.path.dirname(path)), os.path.basename(path))))

    def write_self_line_directive(self):
        self.write_line_directive(self.name, self.lineno + 2)

def gen_function_call(funcname, *args):
    return "%s(%s)" % (funcname, ", ".join(args))

def gen_macro_define(funcname, *args):
    return "#define " + gen_function_call(funcname, *args)

def gen_function_decl(rettype, funcname, *args):
    return "%s %s(%s);" % (rettype, funcname, ", ".join("%s %s" % (a[0], a[1]) for a in args))

def gen_function_head(rettype, funcname, *args):
    return "%s\n%s(%s)" % (rettype, funcname, ", ".join("%s %s" % (a[0], a[1]) for a in args))

def gen_macro_const(name, value):
    return "#define %s %s" % (name, value)

# declaration

class Instruction(object):

    max_nargs = 0
    _instances_dict = {}
    _instances_list = []

    def __init__(self, name, args, attrs, code, code_start_lineno):
        self.name = name;
        self.args = args;
        self.attrs = attrs;
        self.code = code;
        self.code_start_lineno = code_start_lineno
        self.reckon_derivatives()
        self.no = len(Instruction._instances_list)

        # All instance is registed to class
        Instruction._instances_list.append(self)
        Instruction._instances_dict[self.name] = self

    def reckon_derivatives(self):
        self.name_upper = "_".join( [ s.upper() for s in re.findall(r"[A-Z][a-z]*", self.name) ] )
        self.opcode_enumname = "jsFInstruction_OP_" + self.name_upper
        self.opcode_debugname = self.name_upper
        self.opcode_funcname = "jsFState_VMDo" + self.name
        if Instruction.max_nargs < len(self.args):
            Instruction.max_nargs = len(self.args)
        self.signature = self.gen_signature()

    def gen_signature(self):
        suffix = ""
        for a in self.args:
            assert OPRAND_TABLE.has_key(a[0]), "Unknown arg type %s" % (a[0])
            suffix += OPRAND_TABLE[a[0]][0]
        return suffix

    def neverfail(self):
        return not not filter(lambda x: x[0] == 'neverfail', self.attrs)

    def donothing(self):
        return not not filter(lambda x: x[0] == 'donothing', self.attrs)

    def maychangecontext(self):
        return not not filter(lambda x: x[0] == 'maychangecontext', self.attrs)

    def explicitlycalled(self):
        return not not filter(lambda x: x[0] == 'explicitlycalled', self.attrs)

    def checkescapecondition(self):
        return not not filter(lambda x: x[0] == 'checkescapecondition', self.attrs)

    @staticmethod
    def get(name):
        return Instruction._instances_dict.get(name, None)

    @staticmethod
    def to_list():
        return Instruction._instances_list

    @staticmethod
    def to_dict():
        return Instruction._instances_dict

class Fusion:
    _instances_dict = {}
    _inst_buf_size_required = 0
    def __init__(self, name, args, code, match_inst_max):
        self.name = name
        self.args = args
        self.code = code
        self.match_inst_max = match_inst_max
        Fusion._inst_buf_size_required = max(Fusion._inst_buf_size_required, match_inst_max)
        self._instances_dict[self.name] = self

    def get(self, name):
        return Fusion._instances_dict.get(name, None)

    @staticmethod
    def to_dict():
        return Fusion._instances_dict

    @staticmethod
    def get_inst_buffer_size():
        return Fusion._inst_buf_size_required

# parsing process

def parse(infile):
    for line in infile:
        line = line.rstrip()
        if re.match(r"^/\*\*\s+instruction", line):
            read_instruction(infile)
        elif re.match(r"^/\*\*\s+fusion", line):
            read_fusion(infile)

## Hoge in_x:r in_y:i => ['Hoge', [['r', 'in_x'], ['i', 'in_y']]]
def parse_spec(spec_string):
    spec_string_split = re.split(r"\s+", spec_string)
    name = spec_string_split[0]
    args = []
    for a in spec_string_split[1:]:
        a = a.split(":")
        a.reverse()
        if len(a) == 1:
            args.append( [ a[0], "in_%s" % a[0] ] )
        else:
            args.append(a)
    return name, args

def read_instruction(infile):
    for line in infile:
        line = line.rstrip()
        match = re.search(r"[^ \t*].+", line)
        if match:
            spec_string = match.group().strip()
            break
    attr_string_list = []
    for line in infile:
        line = line.rstrip()
        if re.match(r"^\s*\*+/", line):
            break
        match = re.search(r"[^ *].+", line)
        if match:
            attr_string_list.append(match.group().strip())

    name, args = parse_spec(spec_string)

    attrs = [ [ attr_string ] for attr_string in attr_string_list ]
    code = ''
    code_start_lineno = infile.lineno + 1
    for line in infile:
        code += line
        if line.startswith("}"):
            break
    # print "%s" % code
    Instruction(name, args, attrs, code, code_start_lineno)

def read_fusion(infile):
    inst_str = ""
    for line in infile:
        if line.strip() == "*/":
            break
        inst_str += line.lstrip(" \t*").strip()
    name, args = parse_spec(inst_str)

    for line in infile:
        if line.startswith("{"):
            match_inst_max, code = read_fusion_code(infile)
            break
    Fusion(name, args, code, match_inst_max)

def read_fusion_code(infile):

    def is_directive_line(directive_name):
        return line.lstrip().startswith("@%s " % (directive_name)) or line.lstrip().startswith("@%s;" % (directive_name))

    def get_directive_args_str(directive_name):
        return line.split("@%s" % (directive_name))[1].strip().rstrip(";")

    output_string = ""

    match_inst_max = 0
    code_indent = " " * 4
    concat_line_flag = False
    output_in_nextblock = ""

    for line in infile:
        if line.startswith("}"):
            break
        # @match handler
        elif is_directive_line("match"):
            insts_str = get_directive_args_str("match")
            match_instructions = [parse_spec(s.strip()) for s in insts_str.strip(";").split("$")]

            assert len(match_instructions) > 0

            match_inst_max = max(len(match_instructions), match_inst_max)
            var_decls = []
            var_assigns = []
            conditions = []

            for n, i in enumerate(reversed(match_instructions)):
                conditions.append("code%d_pc >= 0" % (n))
                conditions.append("self->fBuffer[code%d_pc].u.OpCode == %s" % (n, Instruction.get(i[0]).opcode_enumname))

                for a in i[1]:
                    var_decls.append( "%s %s;" % (arg_sigchar_to_c_type(a[0]),a[1]))
                for nn, a in enumerate(i[1]):
                    var_assigns.append("%s = self->fBuffer[SII_JS_OPERAND_OFFSET(code%d_pc + %d)].u.%s;" % (a[1], n, nn + 1, arg_sigchar_to_u_field(a[0])))
            output_in_nextblock += "\n".join(var_decls) + "\n\n"
            output_in_nextblock += "\n".join(var_assigns) + "\n"
            output_in_nextblock += "\n"
            output_string += code_indent + "if (" + ((" &&\n" + code_indent + "    ").join(conditions)) + ") "
            concat_line_flag = True
        elif is_directive_line("drop"):
            arg = get_directive_args_str("drop")
            n = int(arg) - 1 if arg != "" else 0
            assert n >= 0
            output_string += code_indent + "jsFCodeBuffer_DropLastInstruction(self, %d);\n" % (n)
        elif is_directive_line("vmcode"):
            directive_args = get_directive_args_str("vmcode")
            inst_name, args_str = [s.strip() for s in directive_args.rstrip(";").split("$", 1)]
            args = [a.strip() for a in args_str.split("$")]
            output_string += code_indent + "return " + gen_function_call("jsFCodeBuffer_Write%s" % inst_name, "self", "in_js", *args) + ";\n"
        else:
            if line.rstrip().endswith("}"):
                code_indent = code_indent[0:-4]

            if concat_line_flag:
                output_string += line.lstrip() + "\n"
            else:
                output_string += code_indent + line.strip() + "\n"
            if line.rstrip().endswith("{"):
                code_indent += " " * 4
                for ll in output_in_nextblock.splitlines():
                    output_string += code_indent + ll + "\n"

            concat_line_flag = False
            output_in_nextblock = ""

    return match_inst_max, output_string

# codegen process

def gen_opcode_enum(out):
    out.writeln("sii_enum (jsFInstruction_EOpCode) {")
    for i in Instruction.to_list():
        out.writeln("    %s," % (i.opcode_enumname))
    out.writeln("    jsFInstruction_NOPCODES")
    out.writeln("};")

def gen_opcode_writer_h(out):
    for i in Instruction.to_list():
        args = ["a%d" % (n + 1) for n, a in enumerate(i.args)]
        out.writeln("#ifdef SII_CONFIG_JS_DEBUG")
        out.write(gen_macro_define("jsFCodeBuffer_Write%s" % (i.name), "self", "js", "a0", *args))
        out.write(" ")
        calls = []
        if i.name in Fusion.to_dict():
            out.write("(")            
            out.write(gen_function_call("jsFCodeBuffer_TryFusion%s" % (i.name), "self", "js", "a0", *args))            
            out.write(" || ")            
            out.write(gen_function_call("jsFCodeBuffer_WriteCode%s" % (i.signature), "self", "js", "a0", i.opcode_enumname, *args))
            out.writeln(")")
        else:            
            out.writeln(gen_function_call("jsFCodeBuffer_WriteCode%s" % (i.signature), "self", "js", "a0", i.opcode_enumname, *args))

        out.writeln("#else /*SII_CONFIG_JS_DEBUG*/") 
        out.write(gen_macro_define("jsFCodeBuffer_Write%s" % (i.name), "self", "js", *args))        
        out.write(" ")
        calls = []
        if i.name in Fusion.to_dict():
            out.write("(")
            out.write(gen_function_call("jsFCodeBuffer_TryFusion%s" % (i.name), "self", "js", *args))
            out.write(" || ")            
            out.write(gen_function_call("jsFCodeBuffer_WriteCode%s" % (i.signature), "self", "js", i.opcode_enumname, *args))
            out.writeln(")")
        else:            
            out.writeln(gen_function_call("jsFCodeBuffer_WriteCode%s" % (i.signature), "self", "js", i.opcode_enumname, *args))
        out.writeln("#endif /*SII_CONFIG_JS_DEBUG*/") 

def gen_debug_opcode_name(out):
    out.writeln("#ifdef SII_CONFIG_DEBUG")
    out.writeln("SII_ROM char * SII_ROM jsFInstruction_gDebugOpCodeName[jsFInstruction_NOPCODES] = {")
    for i in Instruction.to_list():
        out.writeln('    "%s",' % i.opcode_debugname)
    out.writeln("};")
    out.writeln("#endif")

def gen_debug_operand_type(out):
    out.writeln("#ifdef SII_CONFIG_DEBUG")
    out.writeln("const char *")
    out.writeln("jsFInstruction_DebugOperandType(jsFInstruction_EOpCode in_opcode, sii_int in_operand)")
    out.writeln("{")
    out.writeln("    switch (in_opcode) {")
    for i in Instruction.to_list():
        out.writeln("    case %s:" % (i.opcode_enumname))
        if len(i.args) > 0:
            out.writeln("        switch (in_operand) {")
            for j, a in enumerate(i.args):
                out.writeln("        case %d: return \"%s\";" % (j, OPRAND_TABLE[a[0]][3]))
            out.writeln("        }")
        out.writeln("        break;")
    out.writeln("    }")
    out.writeln("    return \"\";")
    out.writeln("}")
    out.writeln("#endif")

def gen_instruction_arglen_table(out):
    out.writeln("sii_int SII_ROM jsFInstruction_gNArgs[jsFInstruction_NOPCODES] = {")
    for i in Instruction.to_list():
        out.writeln("%d," % (len(i.args)), 1)
    out.writeln("};")

def codebuf_writecoden_prototype(n):
    args = [("sii_opaque", "in_operand%d" % (i + 1)) for i in range(n)]
    return gen_function_decl("sii_bool", "jsFCodeBuffer_WriteCode%d" % n, ("jsFCodeBuffer", "*self"), ("jsFState", "*in_js"), ("jsFInstruction_EOpCode", "in_opcode"), *args)
def codebuf_writecoden_prototype_dbg(n):
    args = [("sii_opaque", "in_operand%d" % (i + 1)) for i in range(n)]
    return gen_function_decl("sii_bool", "jsFCodeBuffer_WriteCode%d" % n, ("jsFCodeBuffer", "*self"), ("jsFState", "*in_js"), ("jsFSyntaxNode", "*in_node"), ("jsFInstruction_EOpCode", "in_opcode"), *args)

def codebuf_writecoden_head(n):
    args = [("sii_opaque", "in_operand%d" % (i + 1)) for i in range(n)]
    return gen_function_head("sii_bool", "jsFCodeBuffer_WriteCode%d" % n, ("jsFCodeBuffer", "*self"), ("jsFState", "*in_js"), ("jsFInstruction_EOpCode", "in_opcode"), *args)

def codebuf_writecoden_head_dbg(n):
    args = [("sii_opaque", "in_operand%d" % (i + 1)) for i in range(n)]
    return gen_function_head("sii_bool", "jsFCodeBuffer_WriteCode%d" % n, ("jsFCodeBuffer", "*self"), ("jsFState", "*in_js"), ("jsFSyntaxNode", "*in_node"), ("jsFInstruction_EOpCode", "in_opcode"), *args)

def gen_codebuf_c(out):
    for i in range(0, Instruction.max_nargs + 1):
        out.writeln("#ifdef SII_CONFIG_JS_DEBUG")
        out.writeln(codebuf_writecoden_head_dbg(i))
        out.writeln("#else")
        out.writeln(codebuf_writecoden_head(i))
        out.writeln("#endif")
        out.writeln("{")
        out.writeln("    jsFCodeWord *code;")
        out.writeln("    SII_ASSERT(jsFInstruction_gNArgs[in_opcode] == %d);" % (i))
        out.writeln("#ifdef SII_CONFIG_DEBUG")
        out.writeln("    if (!jsFCodeBuffer_EnsureMoreCapacity(self, in_js, %d))" % (i + 1 + 2))
        out.writeln("#else")
        out.writeln("    if (!jsFCodeBuffer_EnsureMoreCapacity(self, in_js, %d))" % (i + 1))
        out.writeln("#endif")
        out.writeln("        return sii_false;")
        out.writeln("    code = &self->fBuffer[self->fCurrentLength];")
        out.writeln("    jsFCodeBuffer_SetLastPC(self, jsFCodeBuffer_CurrentLength(self));")
        out.writeln("    code[0].u.OpCode = in_opcode;")
        out.writeln("#ifdef SII_CONFIG_JS_DEBUG")
        out.writeln("    if (in_node)")
        out.writeln("    {")
        out.writeln("        code[0].u.DBG.line = in_node->fLineNumber;")
        out.writeln("        code[0].u.DBG.pos = in_node->fLinePos;")
        out.writeln("        code[0].u.DBG.scriptpix = in_node->fScriptPix;")
        out.writeln("    }")
        out.writeln("    else")
        out.writeln("    {")
        out.writeln("        code[0].u.DBG.line = (-1);")
        out.writeln("        code[0].u.DBG.pos = (-1);")
        out.writeln("        code[0].u.DBG.scriptpix = (0);")
        out.writeln("    }")
        out.writeln("#endif /*SII_CONFIG_JS_DEBUG*/")
        for j in range(0, i):
            out.writeln("    code[SII_JS_OPERAND_OFFSET(%d)].u.Opaque = in_operand%d;" % (j + 1, j + 1))
        out.writeln("    self->fCurrentLength += SII_JS_OPERAND_OFFSET(%d);" % (i + 1))
        out.writeln("    return sii_true;")
        out.writeln("}")
    signatures = {}
    for i in Instruction.to_list():
        signatures[i.signature] = i.args
    out.writeln("#ifdef SII_CONFIG_DEBUG")
    for sig in sorted(signatures.keys()):
        args = ["in_a%d" % (n + 1) for n, a in enumerate(signatures[sig])]
        out.writeln("#ifdef SII_CONFIG_JS_DEBUG")
        out.writeln("%s" % (codebuf_writecodesig_head_dbg(signatures[sig], sig)))
        out.writeln("{")
        out.writeln("    return " + gen_function_call("jsFCodeBuffer_WriteCode%s_" % (sig), "self", "in_js", "in_node", "in_opcode", *args) + ";")
        out.writeln("#else /*SII_CONFIG_JS_DEBUG*/")
        out.writeln("%s" % (codebuf_writecodesig_head(signatures[sig], sig)))
        out.writeln("{")
        out.writeln("    return " + gen_function_call("jsFCodeBuffer_WriteCode%s_" % (sig), "self", "in_js", "in_opcode", *args) + ";")
        out.writeln("#endif /*SII_CONFIG_JS_DEBUG*/")
        out.writeln("}")
    out.writeln("#endif")

def arg_sigchar_to_c_type(sigchar):
    return OPRAND_TABLE[sigchar][1]

def arg_sigchar_to_u_field(sigchar):
    return OPRAND_TABLE[sigchar][2]


def codebuf_writecodesig_prototype(args, sig):
    args = [(arg_sigchar_to_c_type(a[0]), "in_a%d" % (n + 1)) for n, a in enumerate(args)]
    return gen_function_decl("sii_bool", "jsFCodeBuffer_WriteCode%s" % (sig),
                             ("jsFCodeBuffer", "*self"),
                             ("jsFState", "*in_js"),
                             ("jsFInstruction_EOpCode", "in_opcode"),
                             *args)
def codebuf_writecodesig_prototype_dbg(args, sig):
    args = [(arg_sigchar_to_c_type(a[0]), "in_a%d" % (n + 1)) for n, a in enumerate(args)]
    return gen_function_decl("sii_bool", "jsFCodeBuffer_WriteCode%s" % (sig),
                             ("jsFCodeBuffer", "*self"),
                             ("jsFState", "*in_js"),
                             ("jsFSyntaxNode", "*in_node"),
                             ("jsFInstruction_EOpCode", "in_opcode"),
                             *args)

def codebuf_writecodesig_head(args, sig):
    args = [(arg_sigchar_to_c_type(a[0]), "in_a%d" % (n + 1)) for n, a in enumerate(args)]
    return gen_function_head("sii_bool", "jsFCodeBuffer_WriteCode%s" % (sig),
                             ("jsFCodeBuffer", "*self"),
                             ("jsFState", "*in_js"),
                             ("jsFInstruction_EOpCode", "in_opcode"),
                             *args)
def codebuf_writecodesig_head_dbg(args, sig):
    args = [(arg_sigchar_to_c_type(a[0]), "in_a%d" % (n + 1)) for n, a in enumerate(args)]
    return gen_function_head("sii_bool", "jsFCodeBuffer_WriteCode%s" % (sig),
                             ("jsFCodeBuffer", "*self"),
                             ("jsFState", "*in_js"),
                             ("jsFSyntaxNode", "*in_node"),
                             ("jsFInstruction_EOpCode", "in_opcode"),
                             *args)

def gen_codebuf_h(out):
    def wrap_arg(n, a):
        if a[0] != "s":
            return "sii_reint_cast(sii_opaque, a%d)" % (n + 1)
        else:
            return "sii_reint_cast(sii_opaque, (jsFState_IsLocalVariableVarSlot(a%d)? jsFState_ClearLocalVariableVarSlotFlag(a%d): a%d))" % (n + 1, n + 1, n + 1)
    for i in range(0, Instruction.max_nargs + 1):
        out.writeln("#ifdef SII_CONFIG_JS_DEBUG")
        out.writeln(codebuf_writecoden_prototype_dbg(i))
        out.writeln("#else /*SII_CONFIG_JS_DEBUG*/")
        out.writeln(codebuf_writecoden_prototype(i))
        out.writeln("#endif /*SII_CONFIG_JS_DEBUG*/")
    signatures = {}
    for i in Instruction.to_list():
        signatures[i.signature] = i.args
    for sig in sorted(signatures.keys()):
        args = ["a%d" % (n + 1) for n, a in enumerate(signatures[sig])]
        out.writeln("#ifdef SII_CONFIG_JS_DEBUG")
        out.write(gen_macro_define("jsFCodeBuffer_WriteCode%s_" % (sig), "self", "js", "a0", "opcode", *args))                
        out.write(" (")
        for n, a in enumerate(signatures[sig]):
            if a[0] == "l":
                out.write("jsFCodeBuffer_RegisterLocalVar(self, js, %d) && " % (n + 1))
        args = [wrap_arg(n, a) for n, a in enumerate(signatures[sig])]        
        out.write(gen_function_call("jsFCodeBuffer_WriteCode%d" % (len(signatures[sig])), "self", "js", "a0", "opcode", *args))
        out.writeln(")")
        out.writeln("#else /*SII_CONFIG_JS_DEBUG*/")
        out.write(gen_macro_define("jsFCodeBuffer_WriteCode%s_" % (sig), "self", "js", "opcode", *args))
        out.write(" (")
        for n, a in enumerate(signatures[sig]):
            if a[0] == "l":
                out.write("jsFCodeBuffer_RegisterLocalVar(self, js, %d) && " % (n + 1))
        args = [wrap_arg(n, a) for n, a in enumerate(signatures[sig])]       
        out.write(gen_function_call("jsFCodeBuffer_WriteCode%d" % (len(signatures[sig])), "self", "js", "opcode", *args))
        out.writeln(")")
        out.writeln("#endif /*SII_CONFIG_JS_DEBUG*/")


    out.writeln("#ifdef SII_CONFIG_DEBUG")
    for sig in sorted(signatures.keys()):
        out.writeln("#ifdef SII_CONFIG_JS_DEBUG")
        out.writeln(codebuf_writecodesig_prototype_dbg(signatures[sig], sig))
        out.writeln("#else /*SII_CONFIG_JS_DEBUG*/")
        out.writeln(codebuf_writecodesig_prototype(signatures[sig], sig))
        out.writeln("#endif /*SII_CONFIG_JS_DEBUG*/")
    out.writeln("#else")
    for sig in sorted(signatures.keys()):
        args = ["a%d" % (n + 1) for n, a in enumerate(signatures[sig])]
        out.writeln ("#ifdef SII_CONFIG_JS_DEBUG")
        out.write(gen_macro_define("jsFCodeBuffer_WriteCode%s" % (sig), "self", "js", "in_node", "opcode", *args))
        out.write(" ")
        out.writeln(gen_function_call("jsFCodeBuffer_WriteCode%s_" % (sig), "self", "js", "in_node", "opcode", *args))
        out.writeln ("#else /*SII_CONFIG_JS_DEBUG*/")
        out.write(gen_macro_define("jsFCodeBuffer_WriteCode%s" % (sig), "self", "js", "opcode", *args))                        
        out.write(" ")      
        out.writeln(gen_function_call("jsFCodeBuffer_WriteCode%s_" % (sig), "self", "js", "opcode", *args))
        out.writeln ("#endif /*SII_CONFIG_JS_DEBUG*/") 

    out.writeln("#endif")



def gen_vm_call_threading(vmspec_filename, out):
    for inst in Instruction.to_list():
        if inst.neverfail():
            out.writeln("static SII_INLINE void")
        else:
            out.writeln("static SII_INLINE sii_bool")
        out.write("jsFState_VMDo%s(jsFState *self, jsFExecContext *ctx" % (inst.name))
        for a in inst.args:
            out.write(", %s %s" % (arg_sigchar_to_c_type(a[0]), a[1]))
        out.writeln(")")
        out.write_line_directive(vmspec_filename, inst.code_start_lineno);
        for line in inst.code.splitlines():
            mo = re.match(r"^(\s*)@changecontext\s+([^;]+);\s*$", line)
            if mo:
                leader = mo.group(1)
                result = mo.group(2)
                out.writeln("%sreturn %s;" % (leader, result))
            else:
                out.writeln("%s" % (line))
        out.write_self_line_directive()

    out.write("""
jsFState_EError
jsFCellFunctionLambda__ExecProgress(jsFCellObject *self, jsFState *in_js, jsFExecContext *in_ctx)
{
    jsFExecContext *ctx;
    jsFCodeWord *codebuf, *inst;
    sii_bool ok;
    sii_int i;

    codebuf = sii_down_cast(jsFCellFunctionLambda *, self)->fLambda->fCodeBuffer.fBuffer;

    for (i = 0; ; ) {

        ctx = jsFState_CurrentContext(in_js);
        if (ctx != in_ctx) {
            if (ctx->fFunction && jsFCellObject_BelongsToFunctionLambdaClass(ctx->fFunction)) {
                in_ctx = ctx;
                self = ctx->fFunction;
                codebuf = sii_down_cast(jsFCellFunctionLambda *, self)->fLambda->fCodeBuffer.fBuffer;
            } else {
                break;
            }
        }

 op_dispatch:
        if (i++ >= SII_JS_MAXPROGRESS)
            break;

        inst = &(codebuf[in_js->fPC++]);
        SII_ASSERT(in_js->fPC <= jsFCodeBuffer_CurrentLength(&sii_down_cast(jsFCellFunctionLambda *, self)->fLambda->fCodeBuffer));

#ifdef SII_CONFIG_JS_USE_STATISTICS
        in_js->fStatistics.fNLambdaExecSteps++;
#endif
        switch (inst[0].u.OpCode) {
""")
    for inst in Instruction.to_list():
        out.writeln("        case %s:" % (inst.opcode_enumname))
        if inst.donothing():
            out.writeln("            goto op_dispatch;")
        else:
            if len(inst.args) != 0:
                out.writeln("            in_js->fPC += SII_JS_OPERAND_OFFSET(%d);" % (len(inst.args)))
            if inst.neverfail():
                out.write("            jsFState_VMDo%s(in_js, ctx" % (inst.name))
            else:
                out.write("            ok = jsFState_VMDo%s(in_js, ctx" % (inst.name))
            for i, a in enumerate(inst.args):
                out.write(", inst[%d].u.%s" % (i + 1, OPRAND_TABLE[a[0]][2]))
            out.writeln(");")
            if inst.neverfail():
                out.writeln("            goto op_dispatch;")
            else:
                out.writeln("            break;")
    out.write("""
        }
        if (!ok) {
            switch (inst[0].u.OpCode) {
            case jsFInstruction_OP_THROW:
            case jsFInstruction_OP_EXIT_FINALLY:
                return jsFState_E_FATAL;
            default:
                return jsFState_LastError(in_js);
            }
        }
    }
    return jsFState_E_OK;
}
""")

def gen_vm_token_threading(vmspec_filename, out):
    for inst in Instruction.to_list():
        if inst.explicitlycalled():
            if inst.neverfail():
                out.writeln("static SII_INLINE void")
            else:
                out.writeln("static SII_INLINE sii_bool")
            out.write("jsFState_VMDo%s(jsFState *self, jsFExecContext *ctx" % (inst.name))
            for a in inst.args:
                out.write(", %s %s" % (arg_sigchar_to_c_type(a[0]), a[1]))
            out.writeln(")")
            out.write_line_directive(vmspec_filename, inst.code_start_lineno);
            out.write("%s" % (inst.code))
            out.write_self_line_directive()

    out.write("""
jsFState_EError
jsFCellFunctionLambda__ExecProgress(jsFCellObject *self, jsFState *in_js, jsFExecContext *in_ctx)
{
    jsFExecContext *ctx;
    jsFCodeWord *codebuf, *inst;
    sii_bool ok;

    codebuf = sii_down_cast(jsFCellFunctionLambda *, self)->fLambda->fCodeBuffer.fBuffer;

 context_change:
    if (jsFState_CheckEscapeCondition(in_js))
        return jsFState_E_POLL_CONTINUE;
    ctx = jsFState_CurrentContext(in_js);
    if (ctx->fFunction && jsFCellObject_BelongsToFunctionLambdaClass(ctx->fFunction)) {
        self = ctx->fFunction;
        codebuf = sii_down_cast(jsFCellFunctionLambda *, self)->fLambda->fCodeBuffer.fBuffer;
    } else {
        return jsFState_E_OK;
    }

 op_dispatch:
    inst = &(codebuf[in_js->fPC]);
    SII_ASSERT(in_js->fPC <= jsFCodeBuffer_CurrentLength(&sii_down_cast(jsFCellFunctionLambda *, self)->fLambda->fCodeBuffer));

#ifdef SII_CONFIG_JS_USE_STATISTICS
    in_js->fStatistics.fNLambdaExecSteps++;
#endif
#ifdef SII_CONFIG_JS_DEBUG

        in_js->fLastLineNumber = inst[0].u.DBG.line;
        in_js->fLastPos = inst[0].u.DBG.pos;
        in_js->fScriptPix = inst[0].u.DBG.scriptpix;

#endif /*SII_CONFIG_JS_DEBUG*/
    switch (inst[0].u.OpCode) {
""")
    for inst in Instruction.to_list():
        out.writeln("    case %s:" % (inst.opcode_enumname))
        if inst.checkescapecondition():
            out.writeln("        if (jsFState_CheckEscapeCondition(in_js))")
            out.writeln("            return jsFState_E_POLL_CONTINUE;")
        out.writeln("        in_js->fPC += SII_JS_OPERAND_OFFSET(%d);" % (len(inst.args) + 1))
        if inst.donothing():
            out.writeln("        goto op_dispatch;")
        else:
            out.writeln("    {")
            for i, a in enumerate(inst.args):
                out.writeln("        %s %s = inst[SII_JS_OPERAND_OFFSET(%d)].u.%s;" % (arg_sigchar_to_c_type(a[0]), a[1], i + 1, OPRAND_TABLE[a[0]][2]))
            if not inst.neverfail():
                out.writeln("        ok = sii_true;")
            out.write_line_directive(vmspec_filename, inst.code_start_lineno);
            h = StringIO(inst.code)
            for line in h:
                line = re.sub(r"\b(self)\b", r"in_js", line)
                line = re.sub(r"^(\s*)(\w+):$", r"\1%s__\2:" % (inst.name), line)
                line = re.sub(r"\bgoto\s+(\w+)\s*;", r"goto %s__\1;" % (inst.name), line)
                mo = re.match(r"^(\s*)(return|@changecontext)\s+([^;]+);\s*$", line)
                if mo:
                    leader = mo.group(1)
                    result = mo.group(3)
                    if mo.group(2) == "return":
                        if result == "sii_false":
                            out.writeln("        %sreturn jsFState_LastError(in_js);" % (leader))
                        elif result == "sii_true":
                            out.writeln("        %sgoto op_dispatch;" % (leader))
                        else:
                            out.writeln("        %s{ ok = %s; goto check_exception; }" % (leader, result))
                    else:
                        assert mo.group(2) == "@changecontext"
                        out.writeln("        %s{ ok = %s; goto check_exception_change_context; }" % (leader, result))
                elif re.match(r"^\s*$", line):
                    out.writeln("")
                else:
                    out.write("        %s" % (line))
            out.write_self_line_directive()
            if inst.neverfail():
                out.writeln("        goto op_dispatch;")
            else:
                # this assert was disabled to elminate Visual C++ warnings
                #out.writeln("        SII_ASSERT_MSG(sii_false, \"Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.\");");
                pass
            out.writeln("    }")
    out.write("""
    } /* end of switch */

    return jsFState_E_OK;

 check_exception:
    if (ok)
        goto op_dispatch;
    else
        return jsFState_LastError(in_js);

 check_exception_change_context:
    if (ok)
        goto context_change;
    else
        return jsFState_LastError(in_js);
}
""")

def gen_vm_direct_threading(vmspec_filename, out):
    out.writeln("#ifdef SII_CONFIG_DEBUG")
    for inst in Instruction.to_list():
        out.writeln("static void %s(void) {}" % (inst.name));
    out.writeln("#endif")
    for inst in Instruction.to_list():
        if inst.explicitlycalled():
            if inst.neverfail():
                out.writeln("static SII_INLINE void")
            else:
                out.writeln("static SII_INLINE sii_bool")
            out.write("jsFState_VMDo%s(jsFState *self, jsFExecContext *ctx" % (inst.name))
            for a in inst.args:
                out.write(", %s %s" % (arg_sigchar_to_c_type(a[0]), a[1]))
            out.writeln(")")
            out.write_line_directive(vmspec_filename, inst.code_start_lineno);
            out.write("%s" % (inst.code))
            out.write_self_line_directive()

    out.write("""
jsFState_EError
jsFCellFunctionLambda__ExecProgress(jsFCellObject *self, jsFState *in_js, jsFExecContext *in_ctx)
{
    static void * SII_ROM label_table[] = {
""")
    for inst in Instruction.to_list():
        out.writeln("        &&L_%s," % (inst.name))
    out.write("""    };
    jsFExecContext *ctx;
    jsFCodeWord *codebuf, *inst;
    sii_bool ok;
#ifdef SII_CONFIG_JS_USE_JIT
    jsFState_EError jit_err;
#endif

    if (!self)
        return sii_reint_cast(jsFState_EError, label_table);

#ifdef SII_CONFIG_JS_USE_JIT
 jit_switch_again:
    switch (jsFNativeFunction_State(&sii_down_cast(jsFCellFunctionLambda *, self)->fLambda->fJITFunction)) {
    case SII_JASM_FUNCFLAG_DORMANT:
        jsFNativeFunction_SetState(&sii_down_cast(jsFCellFunctionLambda *, self)->fLambda->fJITFunction, SII_JASM_FUNCFLAG_COMPILING);
        goto jit_switch_again;
    case SII_JASM_FUNCFLAG_COMPILING:
        jit_err = jsFCellLambda_JITCompile(sii_down_cast(jsFCellFunctionLambda *, self)->fLambda);
        switch (jit_err) {
        case jsFState_E_OK:
            break;
        case jsFState_E_POLL_CONTINUE:
            return jsFState_E_POLL_CONTINUE;
        default:
            return jit_err;
        }
        goto jit_switch_again;
    case SII_JASM_FUNCFLAG_COMPILED:
        return jsFState_E_OK;
    case SII_JASM_FUNCFLAG_CANCELLED:
        break;
    }
#endif

    codebuf = sii_down_cast(jsFCellFunctionLambda *, self)->fLambda->fCodeBuffer.fBuffer;
    ctx = jsFState_CurrentContext(in_js);
    goto op_dispatch;

 context_change:
    if (jsFState_CheckEscapeCondition(in_js))
        return jsFState_E_POLL_CONTINUE;
    ctx = jsFState_CurrentContext(in_js);
    if (ctx->fFunction && jsFCellObject_BelongsToFunctionLambdaClass(ctx->fFunction)) {
        self = ctx->fFunction;
        codebuf = sii_down_cast(jsFCellFunctionLambda *, self)->fLambda->fCodeBuffer.fBuffer;
    } else {
        return jsFState_E_OK;
    }

 op_dispatch:
    inst = &(codebuf[in_js->fPC]);
    SII_ASSERT(in_js->fPC <= jsFCodeBuffer_CurrentLength(&sii_down_cast(jsFCellFunctionLambda *, self)->fLambda->fCodeBuffer));

#ifdef SII_CONFIG_JS_USE_STATISTICS
    in_js->fStatistics.fNLambdaExecSteps++;
#endif
    goto *sii_reint_cast(void *, inst[0].u.OpCode);
""")
    for inst in Instruction.to_list():
        out.writeln(" L_%s:" % (inst.name))

        if inst.checkescapecondition():
            out.writeln("        if (jsFState_CheckEscapeCondition(in_js))")
            out.writeln("            return jsFState_E_POLL_CONTINUE;")
        out.writeln("        in_js->fPC += SII_JS_OPERAND_OFFSET(%d);" % (len(inst.args) + 1))
        if inst.donothing():
            out.writeln("        SII_D(%s());" % (inst.name))
            out.writeln("        goto op_dispatch;")
        else:
            out.writeln("    {")
            for i, a in enumerate(inst.args):
                out.writeln("        %s %s = inst[SII_JS_OPERAND_OFFSET(%d)].u.%s;" % (arg_sigchar_to_c_type(a[0]), a[1], i + 1, OPRAND_TABLE[a[0]][2]))
            if not inst.neverfail():
                out.writeln("        ok = sii_true;")
            out.writeln("        SII_D(%s());" % (inst.name))
            out.write_line_directive(vmspec_filename, inst.code_start_lineno);
            h = StringIO(inst.code)
            for line in h:
                line = re.sub(r"\b(self)\b", r"in_js", line)
                line = re.sub(r"^(\s*)(\w+):$", r"\1%s__\2:" % (inst.name), line)
                line = re.sub(r"\bgoto\s+(\w+)\s*;", r"goto %s__\1;" % (inst.name), line)
                mo = re.match(r"^(\s*)(return|@changecontext)\s+([^;]+);\s*$", line)
                if mo:
                    leader = mo.group(1)
                    result = mo.group(3)
                    if mo.group(2) == "return":
                        if result == "sii_false":
                            out.writeln("    %sreturn jsFState_LastError(in_js);" % (leader))
                        elif result == "sii_true":
                            out.writeln("    %sgoto op_dispatch;" % (leader))
                        else:
                            out.writeln("    %s{ ok = %s; goto check_exception; }" % (leader, result))
                    else:
                        assert mo.group(2) == "@changecontext"
                        out.writeln("    %s{ ok = %s; goto check_exception_change_context; }" % (leader, result))
                elif re.match(r"^\s*$", line):
                    out.writeln("")
                else:
                    out.write("    %s" % (line))
            out.write_self_line_directive()
            if inst.neverfail():
                out.writeln("        goto op_dispatch;")
            else:
                out.writeln("        SII_ASSERT_MSG(sii_false, \"Instruction code must be terminated with return or @changecontext, except neverfail or donothing instruction.\");");
            out.writeln("    }")
    out.write("""
     SII_ASSERT(sii_false);

 check_exception:
    if (ok)
        goto op_dispatch;
    else
        return jsFState_LastError(in_js);

 check_exception_change_context:
    if (ok)
        goto context_change;
    else
        return jsFState_LastError(in_js);
}
""")

def gen_fusion_prototype(out):
    out.writeln(gen_macro_const("jsFCodeBuffer_LAST_PC_BUFFER_SIZE", Fusion.get_inst_buffer_size()))
    for f in sorted(Fusion.to_dict().itervalues(), key=lambda x:x.name):
        assert Instruction.get(f.name)
        args = [("%s" % (arg_sigchar_to_c_type(a[0])), "%s" % (a[1])) for a in f.args]
        out.writeln("#ifdef SII_CONFIG_JS_DEBUG")
        out.writeln(gen_function_decl("sii_bool", "jsFCodeBuffer_TryFusion%s" % (f.name) , ("jsFCodeBuffer", "*self"), ("jsFState", "*in_js"), ("jsFSyntaxNode", "*in_node"), *args))
        out.writeln("#else /*SII_CONFIG_JS_DEBUG*/")
        out.writeln(gen_function_decl("sii_bool", "jsFCodeBuffer_TryFusion%s" % (f.name) , ("jsFCodeBuffer", "*self"), ("jsFState", "*in_js"), *args))
        out.writeln("#endif /*SII_CONFIG_JS_DEBUG*/")

def gen_fusion(out):
    for f in sorted(Fusion.to_dict().itervalues(), key=lambda x:x.name):
        assert Instruction.get(f.name)
        args = [("%s" % (arg_sigchar_to_c_type(a[0])), "%s" % (a[1])) for a in f.args]
        out.writeln("#ifdef SII_CONFIG_JS_DEBUG")
        out.writeln(gen_function_head("sii_bool", "jsFCodeBuffer_TryFusion%s" % (f.name) , ("jsFCodeBuffer", "*self"), ("jsFState", "*in_js"), ("jsFSyntaxNode", "*in_node"), *args))
        out.writeln("#else /*SII_CONFIG_JS_DEBUG*/")
        out.writeln(gen_function_head("sii_bool", "jsFCodeBuffer_TryFusion%s" % (f.name) , ("jsFCodeBuffer", "*self"), ("jsFState", "*in_js"), *args))
        out.writeln("#endif")
        out.writeln("{")
        out.writeln("sii_int " +  ", ".join("code%d_pc" % (i) for i in range(f.match_inst_max)) + ";", 1)
        out.writeln("")
        out.writeln("\n".join("code%d_pc = jsFCodeBuffer_GetLastPC(self, %d);" % (i,i) for i in range(f.match_inst_max)), 1)
        out.writeln("")
        out.writeln(f.code)
        out.writeln("return sii_false;", 1)
        out.writeln("}")


def gen_vim_modeline(out):
    out.writeln("/* vim: set ft=c et ts=4 sw=4 sts=4 : */")

def gen_emacs_modeline(out):
    out.writeln("/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */")

def gen_copyright(out):
    out.writeln("""/*
 *  Copyright(c) 2009-%s ACCESS CO., LTD. All rights reserved.
 */""" % (datetime.date.today().strftime("%Y")))
def gen_headers(out):
    out.writeln("\n#include <sii/js.h>\n") 

# driver

def main(*argv):
    if len(argv) != 2:
        exit(2)
    vmspec_filename = argv[1]
    vm_h_filename = "%s/../include/sii/jsopcode.h" % ( os.path.dirname(vmspec_filename) )
    vm_c_filename = "%s/sii_js_interp_vm.c" % ( os.path.dirname(vmspec_filename) )
    vmspec = VMSpecFile(vmspec_filename)

    h = CodeFile(vm_h_filename, "wt")
    c = CodeFile(vm_c_filename, "wt")

    try:
        parse(vmspec)

        # jsopcode.h
        gen_emacs_modeline(h)
        gen_vim_modeline(h)
        gen_copyright(h)

        gen_headers(h)
        gen_opcode_enum(h)
        gen_opcode_writer_h(h)
        gen_codebuf_h(h)
        gen_fusion_prototype(h)

        # sii_js_vm.inl
        gen_emacs_modeline(c)
        gen_vim_modeline(c)
        gen_copyright(c)

        c.write("#include <sii/js.h>\n")
        c.write("#include \"js/js_private.h\"\n")
        c.write("#include <sii/ccconfig.h>\n")
        c.write("#ifdef SII_CONFIG_JS_USE_DIRECT_THREDING\n")
        gen_vm_direct_threading(vmspec_filename, c)
        c.write("#else\n")
        gen_vm_token_threading(vmspec_filename, c)
        c.write("#endif\n")
        gen_debug_opcode_name(c)
        gen_debug_operand_type(c)
        gen_instruction_arglen_table(c)
        gen_codebuf_c(c)
        gen_fusion(c)

    finally:
        vmspec.close()

if __name__ == "__main__":
    main(*argv)
