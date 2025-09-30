# -*- indent-tabs-mode: nil -*-
# vim: set sw=4 et :

config.set_provides('ccconfig')

config.add_option(('ccconfig_predefined', 'Select predefined ccconfig', 'X86 32BIT'))

def option_interpreter(env):
    for s in env['ccconfig_predefined'].split(' '):
        env.Append(CPPDEFINES = ['SII_CCCONFIG_' + s])
config.set_option_interpreter(option_interpreter)

