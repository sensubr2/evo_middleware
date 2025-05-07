#ifndef _JOS_PCI_H_
#define _JOS_PCI_H_

int32_t j_pci_get_devid(os_bus_h bus);
uint8_t j_pci_get_class(os_bus_h bus);
uint8_t j_pci_get_subclass(os_bus_h bus);
uint8_t j_pci_get_progif(os_bus_h bus);
uint16_t j_pci_get_vendor(os_bus_h bus);

#endif

