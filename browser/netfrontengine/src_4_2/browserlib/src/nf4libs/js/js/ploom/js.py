# -*- indent-tabs-mode: nil -*-
# vim: set sw=4 et :

config.set_libname('js')
#config.set_requires('clib coll string jsutil jsparser jasm vocab datetime jsre unicode tick log')
config.set_requires('clib coll string jsutil jsparser vocab datetime jsre unicode tick log')
#config.set_requires_lib('disasm')

config.add_option(BoolOption('js_statistics', 'Enable statistics for js interpreter', 0))
config.add_option(BoolOption('js_trace', 'Enable event trace for js interpreter', 1))
config.add_option(BoolOption('js_trace_cell', 'Enable cell allocation trace for js interpreter', 0))
config.add_option(BoolOption('js_jit', 'Enable just-in-time compiler', 0))

def option_interpreter(env):
    if env['js_statistics']:
        env.Append(CPPDEFINES = ['SII_CONFIG_JS_USE_STATISTICS'])
    if env['js_trace']:
        env.Append(CPPDEFINES = ['SII_CONFIG_JS_USE_TRACE'])
    if env['js_trace_cell']:
        env.Append(CPPDEFINES = ['SII_CONFIG_JS_USE_CELLTRACEABILITY'])
    if env['js_jit']:
        env.Append(CPPDEFINES = ['SII_CONFIG_JS_USE_JIT'])
config.set_option_interpreter(option_interpreter)

