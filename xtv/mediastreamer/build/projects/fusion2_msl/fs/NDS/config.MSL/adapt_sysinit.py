__author__ = 'ifruchte'

import ConfigParser
import sys
import cStringIO
    
        
def main(sysinit_cfg_file, component_list_file, msl_compoents_file):
    '''
    remove components not in `component_list_file` from `sysinit_cfg_file`,
    and add a new ring level with the MSL components.
    '''
    config = ConfigParser.ConfigParser()
    # optionxform for removing the default lower case behavior
    config.optionxform = str
    config.read(sysinit_cfg_file)

    comp_list = [l.strip() for l in open(component_list_file).readlines()]

    num_ring_levels = 0

    # go over all the ring levels, and remove components that aren't in MSL
    for section in config.sections():
        # fix emtpy option to add "" istend, systemconfig can't handle cases like ARGS=, and we need to change to ARGS=""
        if "CHILD_PROCESS_" in section:
            arg = config.get(section, "ARGS")
            if arg == "":
                config.set(section, "ARGS", '""')

        if "RING_LEVEL_" in section:
            num_ring_levels += 1
            num_of_comp = config.getint(section, "NUM_COMPONENTS")
            comp_to_save = []
            for i in range(num_of_comp):
                comp = config.get(section, "COMPONENT_%d" % (i+1))
                if comp.replace('"', '') not in comp_list:
                    num_of_comp -= 1
                else:
                    comp_to_save.append(comp)
                config.remove_option(section, "COMPONENT_%d" % (i+1))

            # put back the "wanted" components, while re-stamping their numbers
            for i, comp in enumerate(comp_to_save):
                config.set(section, "COMPONENT_%d" % (i+1), comp)

            config.set(section, "NUM_COMPONENTS", str(num_of_comp))


    # read compoents from file
    msl_components = []
    for c in open(msl_compoents_file).readlines():
        comp = c.strip()
        if not comp.startswith("#") and not comp == "": 
            comp = '"%s"' % comp
            msl_components.append(comp)
    
    # add MSL components to the last ring level
    for comp in msl_components:
        num_ring_levels += 1
        num_components = 1
        section = "RING_LEVEL_%d" % num_ring_levels
        config.add_section(section)
        config.set(section, "COMPONENT_%d" % num_components, comp)
        config.set(section,"NUM_COMPONENTS", num_components)
        
    # update the ring level number
    config.set("RING_LEVELS","NUM_RING_LEVELS", num_ring_levels)

    output = cStringIO.StringIO()
    config.write(output)
    print output.getvalue()

if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2], sys.argv[3])
