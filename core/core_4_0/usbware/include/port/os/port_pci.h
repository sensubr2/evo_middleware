/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#ifndef _PORT_PCI_H_
#define _PORT_PCI_H_

uint32_t os_pci_read_config(os_bus_h bus_h, int_t reg, int_t width);
void os_pci_write_config(os_bus_h bus_h, int_t reg, uint32_t val, int_t width);
result_t os_pci_enable_busmaster(os_bus_h bus_h);
uint8_t os_pci_get_slot(os_bus_h bus_h);
uint8_t os_pci_get_function(os_bus_h bus_h);

#endif

