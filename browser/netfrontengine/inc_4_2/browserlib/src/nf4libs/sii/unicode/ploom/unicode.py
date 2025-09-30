# -*- indent-tabs-mode: nil -*-
# vim: set sw=4 et :

config.set_libname('unicode')
config.set_requires('clib')

### Uhg!: dirty
"""
def option_interpreter(env):
    env.Append(LIBS = ['icuuc'])
config.set_option_interpreter(option_interpreter)
"""