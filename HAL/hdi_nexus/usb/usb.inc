
# Add our module name to the list so it can be processed later
HDI_MODULES += USB

# Define the path so we don't have to repeat it
USB_PATH = $(HDI_ROOT)/usb

# The path(s) to our includes
USB_INCLUDES = $(USB_PATH)

# The list of our source files
USB_SOURCES  = $(USB_PATH)/hdiusb.c

# The list of our defines
USB_DEFINES = 



