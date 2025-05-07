/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include "jos_internal.h"

int32_t j_pci_get_devid(os_bus_h bus)
{
    return j_pci_read_config(bus, PCI_IDR, 4);
}

uint8_t j_pci_get_class(os_bus_h bus)
{
    return (uint8_t) j_pci_read_config(bus, PCI_CCBC, 1);
}

uint8_t j_pci_get_subclass(os_bus_h bus)
{
    return (uint8_t) j_pci_read_config(bus, PCI_CCSC, 1);
}
    
uint8_t j_pci_get_progif(os_bus_h bus)
{
    return (uint8_t) j_pci_read_config(bus, PCI_CCR, 1);
}

uint16_t j_pci_get_vendor(os_bus_h bus)
{
    return (uint16_t) j_pci_read_config(bus, PCI_IDR, 2);
}

