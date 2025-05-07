/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
/*
 * Copyright (c) 2004 The NetBSD Foundation, Inc.
 * All rights reserved.
 *
 * This code is derived from software contributed to The NetBSD Foundation
 * by Lennart Augustsson (lennart@augustsson.net) and by Charles M. Hannum.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *        This product includes software developed by the NetBSD
 *        Foundation, Inc. and its contributors.
 * 4. Neither the name of The NetBSD Foundation nor the names of its
 *    contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE NETBSD FOUNDATION, INC. AND CONTRIBUTORS
 * ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE FOUNDATION OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#include <include/jos.h>

#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usbdi_util.h>
#include <dev/usb/usbdivar.h>

static void usbd_ar_pipe(usbd_pipe_handle pipe);
static void usbd_do_request_async_cb(usbd_xfer_handle xfer, 
    usbd_private_handle priv, result_t status);
static void usbd_start_next(usbd_pipe_handle pipe);
static result_t usbd_open_pipe_ival(usbd_interface_handle iface, 
    uint8_t address, uint8_t flags, usbd_pipe_handle *pipe, int_t ival);
static int_t usbd_xfer_isread(usbd_xfer_handle xfer);

static int_t usbd_xfer_isread(usbd_xfer_handle xfer)
{
    if (xfer->rqflags & URQ_REQUEST)
        return (xfer->request.bmRequestType & UT_READ);
    else
        return (xfer->pipe->endpoint->edesc->bEndpointAddress & UE_DIR_IN);
}

#ifdef USB_DEBUG
void usbd_dump_iface(struct usbd_interface *iface)
{
    jprintf("usbd_dump_iface: iface=%p\n", iface);
    if (iface == NULL)
        return;
    jprintf(" device=%p idesc=%p index=%d altindex=%d priv=%p\n",
        iface->device, iface->idesc, iface->index, iface->altindex,
        iface->priv);
}

void usbd_dump_device(struct usbd_device *dev)
{
    jprintf("usbd_dump_device: dev=%p\n", dev);
    if (dev == NULL)
        return;
    jprintf(" bus=%p default_pipe=%p\n", dev->bus, dev->default_pipe);
    jprintf(" address=%d config=%d depth=%d speed=%d self_powered=%d "
        "power=%d langid=%d\n",
        dev->address, dev->config, dev->depth, dev->speed,
        dev->self_powered, dev->power, dev->langid);
}

void usbd_dump_endpoint(struct usbd_endpoint *endp)
{
    jprintf("usbd_dump_endpoint: endp=%p\n", endp);
    if (endp == NULL)
        return;
    jprintf(" edesc=%p refcnt=%d\n", endp->edesc, endp->refcnt);
    if (endp->edesc)
        jprintf(" bEndpointAddress=0x%02x\n", endp->edesc->bEndpointAddress);
}

void usbd_dump_queue(usbd_pipe_handle pipe)
{
    usbd_xfer_handle xfer;

    jprintf("usbd_dump_queue: pipe=%p\n", pipe);
    TAILQ_FOREACH(xfer, &pipe->queue, next) 
    {
        jprintf("  xfer=%p\n", xfer);
    }
}

void usbd_dump_pipe(usbd_pipe_handle pipe)
{
    jprintf("usbd_dump_pipe: pipe=%p\n", pipe);
    if (pipe == NULL)
        return;
    usbd_dump_iface(pipe->iface);
    usbd_dump_device(pipe->device);
    usbd_dump_endpoint(pipe->endpoint);
    jprintf(" (usbd_dump_pipe:)\n refcnt=%ld running=%d aborting=%d\n",
        pipe->refcnt, pipe->running, pipe->aborting);
    jprintf(" intrxfer=%p, repeat=%d, interval=%d\n",
        pipe->intrxfer, pipe->repeat, pipe->interval);
}
#endif

result_t usbd_open_pipe(usbd_interface_handle iface, uint8_t  address,
    uint8_t flags, usbd_pipe_handle *pipe)
{
    return (usbd_open_pipe_ival(iface, address, flags, pipe,
        USBD_DEFAULT_INTERVAL));
}

result_t usbd_open_pipe_ival(usbd_interface_handle iface, uint8_t  address,
    uint8_t flags, usbd_pipe_handle *pipe, int_t ival)
{
    usbd_pipe_handle p;
    struct usbd_endpoint *ep;
    result_t err;
    int_t i;

    DBG_V(DHOST_USBDI,("usbd_open_pipe: iface=%p address=0x%x flags=0x%x\n",
        iface, address, flags));

    for (i = 0; i < iface->idesc->bNumEndpoints; i++) 
    {
        ep = &iface->endpoints[i];
        if (ep->edesc == NULL)
            return UWE_IO;
        if (ep->edesc->bEndpointAddress == address)
            goto found;
    }
    return UWE_INVAL;
found:
    if ((flags & USBD_EXCLUSIVE_USE) && ep->refcnt != 0)
        return UWE_BUSY;
    err = usbd_setup_pipe(iface->device, iface, ep, ival, &p);
    if (err)
        return (err);
    LIST_INSERT_HEAD(&iface->pipes, p, next);
    *pipe = p;
    return UWE_OK;
}

result_t usbd_open_pipe_intr(usbd_interface_handle iface, uint8_t  address,
    uint8_t xfer_flags, usbd_pipe_handle *pipe, usbd_private_handle priv,
    mem_desc_h membuf, uint32_t len, usbd_callback cb, int_t ival)
{
    result_t err;
    usbd_xfer_handle xfer;
    usbd_pipe_handle ipipe;

    DBG_V(DHOST_USBDI, ("usbd_open_pipe_intr: address=0x%x xfer_flags=0x%x "
        "len=%ld\n", address, xfer_flags, len));

    err = usbd_open_pipe_ival(iface, address, USBD_EXCLUSIVE_USE,
        &ipipe, ival);
    if (err)
        return (err);
    xfer = usbd_alloc_xfer(iface->device);
    if (xfer == NULL) 
    {
        err = UWE_NOMEM;
        goto bad1;
    }
    usbd_setup_xfer(xfer, ipipe, priv, membuf, len, xfer_flags,
        USBD_NO_TIMEOUT, cb);
    ipipe->intrxfer = xfer;
    ipipe->repeat = 1;
    err = usbd_transfer(xfer);
    *pipe = ipipe;
    if (err != UWE_INPROGRESS && err)
        goto bad2;
    return UWE_OK;

bad2:
    ipipe->intrxfer = NULL;
    ipipe->repeat = 0;
    usbd_free_xfer(xfer);
bad1:
    usbd_close_pipe(ipipe);
    return (err);
}

void usbd_close_pipe(usbd_pipe_handle pipe)
{
    KASSERT(pipe, ("usbd_close_pipe: pipe==NULL\n"));

    if (--pipe->refcnt != 0)
        return;

    if (TAILQ_FIRST(&pipe->queue))
    {
        DBG_E(DHOST_USBDI, ("usbd_close_pipe: Trying to close pipe with "
            "pending requests\n"));
        return;
    }
    LIST_REMOVE(pipe, next);
    pipe->endpoint->refcnt--;
    pipe->methods->close(pipe);
    
    if (pipe->intrxfer != NULL)
        usbd_free_xfer(pipe->intrxfer);
    
    jfree(pipe);
}

static void usbd_buffer_finalize(usbd_xfer_handle xfer, bool_t free_buffer)
{
    uint32_t size = xfer->length;
    struct usbd_bus *bus = xfer->pipe->device->bus;
    uint8_t xfer_type = xfer->pipe->endpoint->edesc->bmAttributes & UE_XFERTYPE;

    /* Get transfer size and check its reasonable */
    if (!size)
        return;
  
    DBG_V(DHOST_USBDI, ("USBDI: Fixup buffer [%x:%x:%x] size %d free %d\n",
        xfer->hcd_buffer->vaddr,
        xfer->hcd_buffer->paddr,
        xfer->hcd_buffer->sg_list,
        size, free_buffer));

    /* Copy data back if it is an IN transfer */
    if ((xfer->rqflags & URQ_AUTO_DMABUF) && usbd_xfer_isread(xfer))
    {
        DBG_I(DHOST_USBDI, ("USBDI: Copy back data from %x to %x\n",
            xfer->hcd_buffer->vaddr, xfer->class_buffer));

        j_memcpy(xfer->class_buffer->vaddr, xfer->hcd_buffer->vaddr, 
            xfer_type != UE_ISOCHRONOUS ? xfer->actlen : xfer->length);
    }

    /* Do we need to free anything */
    if (!free_buffer)
        return;

    /* Free the temp buffer if such was used */
    if ((xfer->rqflags & URQ_AUTO_DMABUF))
    {
        DBG_W(DHOST_USBDI, ("USBDI: Freeing temp buffer\n"));

        /* Free the temp buffer */
        bus->methods->freem(bus, &xfer->priv_dmabuf);
      
        /* The buffer is no longer temp */
        xfer->rqflags &= ~URQ_AUTO_DMABUF;
    }

    /* Remove HCD buffer */
    xfer->hcd_buffer = NULL;
}

#ifdef DEBUG
static result_t sg_list_check(mem_desc_h membuf, uint32_t size, 
    uint16_t max_packet_size)
{
    uint32_t vaddr = (uint32_t)membuf->vaddr;
    uint32_t first_size;

    if (!membuf->sg_list)
    {
        DBG_E(DHOST_USBDI, ("USBDI: No SG list given to transfer\n"));
        return UWE_OK;
    }

    if (!size)
    {
        DBG_E(DHOST_USBDI, ("USBDI: SG List for a zero length transfer\n"));
        return UWE_OK;
    }

    first_size = MIN(PAGE_SIZE - (vaddr % PAGE_SIZE), size);
    if ((first_size % max_packet_size) && size > first_size)
    {
        DBG_E(DHOST_USBDI, ("USBDI: Size of data on first page of SG list "
            "is %d and not max packet = %d aligned\n",
            first_size, max_packet_size));
        return UWE_INVAL;
    }

    /* Our transfer has atleast one full PAGE, check that the page can be
     * transferred as a collection of max_packet_sizes */
    if (((size - first_size) > PAGE_SIZE) && (PAGE_SIZE % max_packet_size))
    {
        DBG_E(DHOST_USBDI, ("USBDI: PAGE_SIZE is not multiple of max packet "
            "size\n"));
        return UWE_INVAL;
    }

    return UWE_OK;
}

static void sg_list_dump(mem_desc_h membuf, uint32_t size)
{
    int_t page = 0;
    uint32_t size_left = size;
    phys_addr *sg_list = membuf->sg_list;
    uint32_t vaddr = (uint32_t)membuf->vaddr;

    DBG_E(DHOST_USBDI, ("USBDI: Dumping sg_list %p, size %d\n", membuf, size));

    if (!sg_list)
    {
        DBG_E(DHOST_USBDI, ("USBDI: No SG list given to transfer\n"));
        return;
    }

    if (!size_left)
    {
        DBG_E(DHOST_USBDI, ("USBDI: SG List for a zero length transfer\n"));
        return;
    }

    DBG_E(DHOST_USBDI, (" -- %d: First page %x (offset %x, size on page %d)\n",
        page, sg_list[page], vaddr % PAGE_SIZE, 
        MIN(PAGE_SIZE - (vaddr % PAGE_SIZE), size_left)));

    size_left -= MIN(PAGE_SIZE - (vaddr % PAGE_SIZE), size_left);
    page ++;
        
    while (size_left >= PAGE_SIZE)
    {
        if (sg_list[page] % PAGE_SIZE)
        {
            DBG_E(DHOST_USBDI, ("USBDI: Page %d is not PAGE aligned %x\n",
                page, sg_list[page]));
        }

        DBG_E(DHOST_USBDI, (" -- %d: %x\n", page, sg_list[page]));

        size_left -= PAGE_SIZE;
        page ++;
    }

    if (size_left)
    {
        DBG_E(DHOST_USBDI, (" -- %d: Last page %x (size on last page %d)\n",
            page, sg_list[page], size_left)); 
    }
}
#endif

static result_t usbd_buffer_setup(usbd_xfer_handle xfer)
{
    uint8_t xfer_type = xfer->pipe->endpoint->edesc->bmAttributes & UE_XFERTYPE;
    struct usbd_bus *bus = xfer->pipe->device->bus;
    uint8_t transfer_data_map;
    uint8_t hcd_data_map;
    uint32_t size = xfer->length;
    result_t err;
    
    /* For Isoc we get the size from the transfer size map */
    if (xfer_type == UE_ISOCHRONOUS)
    {
        uint32_t i;

        for (size = 0, i = 0; i < xfer->nframes; i++)
            size += xfer->frlengths[i];

        /* For isoc update the xfer length according to total frame sizes */
        xfer->length = size;
    }

    /* For 0 length transfers, do not create any buffers */
    if (!size)
        return UWE_OK;

    /* Verify we have a class buffer to send */
    if (!xfer->class_buffer)
    {
        DBG_E(DHOST_USBDI, ("USBDI: No class-buffer provided to transfer\n"));
        return UWE_PARAM;
    }

    /* Is this buffer already correctly set ? */
    if (xfer->rqflags & URQ_AUTO_DMABUF)
    {
        KASSERT(xfer->hcd_buffer, ("USBDI: Buffer marked as auto-allocated "
            "but no hcd_buffer is set\n"));
        goto Exit;
    }
    
    /* Check what kind of buffer access we have to the data */
    if (!xfer->class_buffer->vaddr)
    {
        DBG_E(DHOST_USBDI, ("usbd_transfer: Transfer with no virtual buffer "
            "address\n"));
        return UWE_PARAM;
    }
    transfer_data_map = HCD_DATA_VIRT;
    
    if (xfer->class_buffer->paddr)
        transfer_data_map |= HCD_DATA_PHYS;

    if (xfer->class_buffer->sg_list)
        transfer_data_map |= HCD_DATA_SG;

    /* We do not support SG for Isochronous transfers */
    if (xfer_type == UE_ISOCHRONOUS)
        transfer_data_map &= ~HCD_DATA_SG;

#ifdef DEBUG
    if (xfer->class_buffer->sg_list)
    {
        if (sg_list_check(xfer->class_buffer, size,
            UGETW(xfer->pipe->endpoint->edesc->wMaxPacketSize)))
        {
            return UWE_INVAL;
        }

        DBG_X(DHOST_USBDI, ("USBDI: Dumping Class provided SG:\n"));
        DBG_RUN(DHOST_USBDI, DL_EX_VERBOSE, 
            sg_list_dump(xfer->class_buffer, size));
    }
#endif

    /* Get what HCD supports */
    hcd_data_map = xfer->device->bus->support_map;

#ifdef DEBUG
    if (!hcd_data_map)
    {
        DBG_E(DHOST_USBDI, ("USBDI: [%s] does not support any transfer "
            "methods\n", j_device_get_nameunit(bus->bdev)));
        return UWE_NOTSUP;
    }
#endif

    DBG_X(DHOST_USBDI, ("USBDI: Transfer map %1x HCD map %1x\n",
        transfer_data_map, hcd_data_map));

    /* Is the passed buffer supported by controller as is ? */
    if (transfer_data_map & hcd_data_map)
    {
        xfer->hcd_buffer = xfer->class_buffer;
        goto Exit;
    }

    /* We always get the virtual address, but the physical and scatter-gather
     * pointers are optional. We must mach these with the types the controller
     * support, in 3 cases a creation of a "temp buffer" is needed:
     * 
     * Case   HCD Support  User Provided        Action
     * ------------------------------------------------
     *  1   | Virt        | Virt              | Match
     *  2   | Virt        | Virt + Phys       | Match 
     *  3   | Virt        | Virt + SG         | Match
     *  4   | Virt        | Virt + Phys + SG  | Match
     *  5   | Phys        | Virt              | Create temp
     *  6   | Phys        | Virt + Phys       | Match
     *  7   | Phys        | Virt + SG         | Create temp
     *  8   | Phys        | Virt + Phys + SG  | Match
     *  9   | SG + Phys   | Virt              | Create temp
     *  10  | SG + Phys   | Virt + Phys       | Match
     *  11  | SG + Phys   | Virt + SG         | Match
     *  12  | SG + Phys   | Virt + Phys + SG  | Match
     *
     *  This means that all but 5,7,9 are matched in the test above,
     *  and for these three we need a temp buffer */
    
    /* Create temp buffer */
    DBG_V(DHOST_USBDI, ("USBDI: Allocating dummy buffer size %d\n", size));

    /* Get a nice fat buffer from our queues */
    err = bus->methods->allocm(bus, &xfer->priv_dmabuf, size);
    if (err)
        return (err);

    /* Setup HCD buffer to the newly allocated one */
    xfer->hcd_buffer = jdma_buffer_get(xfer->priv_dmabuf);

    /* Remember that we allocated a temp buffer */
    xfer->rqflags |= URQ_AUTO_DMABUF;

    /* Copy data to new buffer if OUT transfer */
    if (!usbd_xfer_isread(xfer))
    {
        DBG_W(DHOST_USBDI, ("USBDI: Copy from orig %x to temp\n",
            xfer->class_buffer->vaddr, xfer->hcd_buffer->vaddr));

        j_memcpy(xfer->hcd_buffer->vaddr, xfer->class_buffer->vaddr, size);
    }

Exit:
    return UWE_OK;
}

void usb_timeout_task(void *arg)
{
    usbd_xfer_handle xfer = (usbd_xfer_handle)arg;

    DBG_W(DHOST_USBDI, ("USBDI: Timeout on xfer %p\n", xfer));

    xfer->rqflags &= ~URQ_TIMEOUT_SET;
    xfer->pipe->methods->abort(xfer, UWE_TIMEDOUT);
}

static void timeout_task_stop(usbd_xfer_handle xfer)
{
    if (!(xfer->rqflags & URQ_TIMEOUT_SET))
        return;

    jtask_stop(xfer->timeout_handle);

    xfer->rqflags &= ~URQ_TIMEOUT_SET;

    DBG_V(DHOST_USBDI, ("USBDI: Stopped timeout task for %p\n", xfer));
}

static void timeout_task_start(usbd_xfer_handle xfer)
{
    result_t rc = UWE_INVAL;

    if (!xfer->timeout)
        goto Exit;

    if (xfer->device->bus->use_polling)
        goto Exit;

    rc = jtask_schedule(xfer->timeout_handle, xfer->timeout,
        usb_timeout_task, xfer);
    if (rc)
    {
        DBG_E(DHOST_USBDI, ("USBDI: Error starting timeout task %d\n", rc));
        goto Exit;
    }

    xfer->rqflags |= URQ_TIMEOUT_SET;

Exit:
    DBG_V(DHOST_USBDI, ("USBDI: Start timeout task for %p - %d\n", xfer, rc));
}

static result_t device_transfer(usbd_xfer_handle xfer)
{
    usbd_pipe_handle pipe = xfer->pipe;
    result_t err;

    /* Check if HCD needs any pre-start preparations */
    if (pipe->methods->transfer)
    {
        err = pipe->methods->transfer(xfer);
        if (err)
            return (err);
    }
    
    /* Insert last in queue. */
    err = usb_insert_transfer(xfer);
    if (err)
        return (err);

    /* Pipe isn't running, start it */
    usbd_start_next(pipe);

    return UWE_INPROGRESS;
}

result_t usbd_transfer(usbd_xfer_handle xfer)
{
    usbd_pipe_handle pipe = xfer->pipe;
    usbd_bus_handle bus = pipe->device->bus;
    result_t err;

    DBG_X(DHOST_USBDI, ("usbd_transfer: xfer=%p, flags=%d, pipe=%p, "
        "running=%d size=%ld\n", xfer, xfer->flags, pipe, pipe->running,
        xfer->length));
#ifdef USB_DEBUG
    if (DBG_GET_LEVEL(DHOST_USBDI) >= DL_EX_VERBOSE)
        usbd_dump_queue(pipe);
#endif
    xfer->done = 0;

    if (pipe->aborting)
        return UWE_ABORTED;

    if (!bus->methods->is_active(bus))
        return UWE_ABORTED;

    err = usbd_buffer_setup(xfer);
    if (err)
        return err;

    DBG_V(DHOST_USBDI, ("USBDI: Transfer buff [%x:%x:%x]\n",
        xfer->class_buffer->vaddr,
        xfer->class_buffer->paddr,
        xfer->class_buffer->sg_list));

    /* Submit the transfer to the controller */
    err = device_transfer(xfer);

    /* Check that the transfer was indeed started or release resources */
    if (err != UWE_INPROGRESS && err) 
    {
        DBG_W(DHOST_USBDI, ("Error starting transfer\n"));
        usbd_buffer_finalize(xfer, 1);
    }

    if (!(xfer->flags & USBD_SYNCHRONOUS))
        return (err);

    /* Sync transfer, wait for completion. */
    if (err != UWE_INPROGRESS)
        return (err);
    if (!xfer->done) 
    {
        if (pipe->device->bus->use_polling)
            j_panic("usbd_transfer: not done");
        jmsleep(xfer->sleep_handle, 0);
    }
    return (xfer->status);
}

/* Like usbd_transfer(), but waits for completion. */
result_t usbd_sync_transfer(usbd_xfer_handle xfer)
{
    xfer->flags |= USBD_SYNCHRONOUS;
    return (usbd_transfer(xfer));
}

void *usbd_alloc_buffer(usbd_xfer_handle xfer, uint32_t size)
{
    struct usbd_bus *bus = xfer->device->bus;
    result_t err;

    KASSERT(!(xfer->rqflags & (URQ_DEV_DMABUF | URQ_AUTO_DMABUF)),
        ("usbd_alloc_buffer: xfer already has a buffer\n"));

    err = bus->methods->allocm(bus, &xfer->priv_dmabuf, size);
    if (err)
        return (NULL);

    xfer->class_buffer = jdma_buffer_get(xfer->priv_dmabuf);
    
    xfer->rqflags |= URQ_DEV_DMABUF;

    return (xfer->class_buffer->vaddr);
}

void usbd_free_buffer(usbd_xfer_handle xfer)
{
    KASSERT((xfer->rqflags & URQ_DEV_DMABUF),
        ("usbd_free_buffer: no buffer\n"));
    
    xfer->rqflags &= ~URQ_DEV_DMABUF;
    
    xfer->class_buffer = NULL;

    xfer->device->bus->methods->freem(xfer->device->bus, &xfer->priv_dmabuf);
}

void *usbd_get_buffer(usbd_xfer_handle xfer)
{
    if (!(xfer->rqflags & URQ_DEV_DMABUF))
        return (0);
    return (KERNADDR(&xfer->priv_dmabuf, 0));
}

usbd_xfer_handle usbd_alloc_xfer(usbd_device_handle dev)
{
    usbd_xfer_handle xfer;
    result_t rc = UWE_OK;

    xfer = dev->bus->methods->allocx(dev->bus);
    if (xfer == NULL)
    {
        DBG_E(DHOST_USBDI, ("usbd_alloc_xfer: failed allocate xfer\n"));
        goto Error;
    }

    xfer->release = NULL;
    xfer->device = dev;

    rc = jmsleep_init(&xfer->sleep_handle);
    rc |= jmsleep_init(&xfer->abort_sleep_h);
    if (rc) 
    {
        DBG_E(DHOST_USBDI, ("usbd_alloc_xfer() sleep_handle FAILED\n"));
        goto Error;
    }

    rc = jtask_init(&xfer->timeout_handle, TASK_CORE);
    if (rc)
    {
        DBG_E(DHOST_USBDI, ("usbd_alloc_xfer() jtask_init failed\n"));
        goto Error;
    }

    DBG_X(DHOST_USBDI, ("usbd_alloc_xfer() = %p\n", xfer));
    return (xfer);

Error:
    if (xfer)
    {
        if (xfer->sleep_handle)
            jmsleep_uninit(xfer->sleep_handle);
        if (xfer->abort_sleep_h)
            jmsleep_uninit(xfer->abort_sleep_h);
        
        xfer->device->bus->methods->freex(xfer->device->bus, xfer);
    }
    return NULL;
}

void usbd_free_xfer(usbd_xfer_handle xfer)
{
    DBG_X(DHOST_USBDI, ("usbd_free_xfer: %p\n", xfer));

    if (xfer->rqflags & URQ_AUTO_DMABUF)
    {
        struct usbd_bus *bus = xfer->device->bus;

        DBG_E(DHOST_USBDI, ("USBDI: Xfer's temp buffer was not freed "
            "correclty on transfer completion\n"));
        
        bus->methods->freem(bus, &xfer->priv_dmabuf);
        xfer->rqflags &= ~URQ_AUTO_DMABUF;
    }

    if (xfer->rqflags & URQ_DEV_DMABUF)
        usbd_free_buffer(xfer);

    jtask_stop(xfer->timeout_handle);
    jtask_uninit(xfer->timeout_handle);
    jmsleep_uninit(xfer->sleep_handle);
    xfer->sleep_handle = NULL;
    jmsleep_uninit(xfer->abort_sleep_h);
    xfer->abort_sleep_h = NULL;
    xfer->device->bus->methods->freex(xfer->device->bus, xfer);
}

void usbd_setup_xfer(usbd_xfer_handle xfer, usbd_pipe_handle pipe,
    usbd_private_handle priv, mem_desc_h membuf, uint32_t length, 
    uint16_t flags, uint32_t timeout, usbd_callback callback)
{
    xfer->pipe = pipe;
    xfer->priv = priv;
    xfer->class_buffer = membuf;
    xfer->length = length;
    xfer->actlen = 0;
    xfer->flags = flags;
    xfer->timeout = timeout;
    xfer->status = UWE_NOTSTARTED;
    xfer->callback = callback;
    xfer->rqflags &= ~URQ_REQUEST;
    xfer->nframes = 0;
}

void usbd_setup_default_xfer(usbd_xfer_handle xfer, usbd_device_handle dev,
    usbd_private_handle priv, uint32_t timeout, usb_device_request_t *req, 
    mem_desc_h membuf, uint32_t length, uint16_t flags, usbd_callback callback)
{
    xfer->pipe = dev->default_pipe;
    xfer->priv = priv;
    xfer->class_buffer = membuf;
    xfer->length = length;
    xfer->actlen = 0;
    xfer->flags = flags;
    xfer->timeout = timeout;
    xfer->status = UWE_NOTSTARTED;
    xfer->callback = callback;
    xfer->request = *req;
    xfer->rqflags |= URQ_REQUEST;
    xfer->nframes = 0;
}

void usbd_setup_isoc_xfer(usbd_xfer_handle xfer, usbd_pipe_handle pipe,
    usbd_private_handle priv, mem_desc_h membuf, uint16_t *frlengths, 
    uint32_t nframes, uint16_t flags, usbd_callback callback)
{
    xfer->pipe = pipe;
    xfer->priv = priv;
    
    if (!(xfer->rqflags & URQ_DEV_DMABUF))
        xfer->class_buffer = membuf;

    xfer->length = 0;
    xfer->actlen = 0;
    xfer->flags = flags | USBD_SHORT_XFER_OK;
    xfer->timeout = USBD_NO_TIMEOUT;
    xfer->status = UWE_NOTSTARTED;
    xfer->callback = callback;
    xfer->rqflags &= ~URQ_REQUEST;
    xfer->frlengths = frlengths;
    xfer->nframes = nframes;
}

void usbd_get_xfer_status(usbd_xfer_handle xfer, usbd_private_handle *priv,
    mem_desc_h *membuf, uint32_t *count, result_t *status)
{
    if (priv != NULL)
        *priv = xfer->priv;
    if (membuf != NULL)
        *membuf = xfer->class_buffer;
    if (count != NULL)
        *count = xfer->actlen;
    if (status != NULL)
        *status = xfer->status;
}

usb_config_descriptor_t *usbd_get_config_descriptor(usbd_device_handle dev)
{
    KASSERT(dev, ("usbd_get_config_descriptor: dev == NULL\n"));
    return (dev->cdesc);
}

usb_interface_descriptor_t *usbd_get_interface_descriptor(
    usbd_interface_handle iface)
{
    KASSERT(iface, ("usbd_get_interface_descriptor: dev == NULL\n"));
    return (iface->idesc);
}

usb_device_descriptor_t *usbd_get_device_descriptor(usbd_device_handle dev)
{
    return (&dev->ddesc);
}

usb_endpoint_descriptor_t *usbd_interface2endpoint_descriptor(
    usbd_interface_handle iface, uint8_t  address)
{
    if (address >= iface->idesc->bNumEndpoints)
        return (0);
    return (iface->endpoints[address].edesc);
}

void usbd_abort_pipe(usbd_pipe_handle pipe)
{
    KASSERT(pipe, ("usbd_close_pipe: pipe==NULL\n"));
    usbd_ar_pipe(pipe);
}

result_t usbd_clear_endpoint_stall(usbd_pipe_handle pipe)
{
    usbd_device_handle dev = pipe->device;
    usb_device_request_t req;
    result_t err;

    DBG_X(DHOST_USBDI, ("usbd_clear_endpoint_stall\n"));

    /*
     * Clearing en endpoint stall resets the endpoint toggle, so
     * do the same to the HC toggle.
     */
    pipe->methods->cleartoggle(pipe);

    req.bmRequestType = UT_WRITE_ENDPOINT;
    req.bRequest = UR_CLEAR_FEATURE;
    USETW(req.wValue, UF_ENDPOINT_HALT);
    USETW(req.wIndex, pipe->endpoint->edesc->bEndpointAddress);
    USETW(req.wLength, 0);
    err = usbd_do_request(dev, &req, 0);
    return (err);
}

result_t usbd_clear_endpoint_stall_async(usbd_pipe_handle pipe)
{
    usbd_device_handle dev = pipe->device;
    usb_device_request_t req;
    result_t err;

    pipe->methods->cleartoggle(pipe);

    req.bmRequestType = UT_WRITE_ENDPOINT;
    req.bRequest = UR_CLEAR_FEATURE;
    USETW(req.wValue, UF_ENDPOINT_HALT);
    USETW(req.wIndex, pipe->endpoint->edesc->bEndpointAddress);
    USETW(req.wLength, 0);
    err = usbd_do_request_async(dev, &req, 0);
    return (err);
}

void usbd_clear_endpoint_toggle(usbd_pipe_handle pipe)
{
    pipe->methods->cleartoggle(pipe);
}

result_t usbd_endpoint_count(usbd_interface_handle iface, uint8_t *count)
{
    if (iface == NULL || iface->idesc == NULL) 
    {
        jprintf("usbd_endpoint_count: NULL pointer\n");
        return UWE_PARAM;
    }

    *count = iface->idesc->bNumEndpoints;
    return UWE_OK;
}

result_t usbd_interface_count(usbd_device_handle dev, uint8_t *count)
{
    if (dev->cdesc == NULL)
        return UWE_STATE;
    *count = dev->cdesc->bNumInterface;
    return UWE_OK;
}

void usbd_interface2device_handle(usbd_interface_handle iface,
    usbd_device_handle *dev)
{
    *dev = iface->device;
}

result_t usbd_device2interface_handle(usbd_device_handle dev,
    uint8_t ifaceno, usbd_interface_handle *iface)
{
    if (dev->cdesc == NULL)
        return UWE_STATE;
    if (ifaceno >= dev->cdesc->bNumInterface)
        return UWE_INVAL;
    *iface = &dev->ifaces[ifaceno];
    return UWE_OK;
}

usbd_device_handle usbd_pipe2device_handle(usbd_pipe_handle pipe)
{
    return (pipe->device);
}

result_t usbd_set_interface(usbd_interface_handle iface, int_t altidx)
{
    usb_device_request_t req;
    result_t err;
    void *endpoints;

    if (LIST_FIRST(&iface->pipes) != 0)
        return UWE_BUSY;

    endpoints = iface->endpoints;
    err = usbd_fill_iface_data(iface->device, iface->index, altidx);
    if (err)
        return (err);

    /* new setting works, we can free old endpoints */
    if (endpoints != NULL)
        jfree(endpoints);

    KASSERT(iface->idesc, ("usbd_set_interface: NULL pointer\n"));

    req.bmRequestType = UT_WRITE_INTERFACE;
    req.bRequest = UR_SET_INTERFACE;
    USETW(req.wValue, iface->idesc->bAlternateSetting);
    USETW(req.wIndex, iface->idesc->bInterfaceNumber);
    USETW(req.wLength, 0);
    return (usbd_do_request(iface->device, &req, 0));
}

int_t usbd_get_no_alts(usb_config_descriptor_t *cdesc, int_t ifaceno)
{
    char *p = (char *)cdesc;
    char *end = p + UGETW(cdesc->wTotalLength);
    usb_interface_descriptor_t *d;
    int_t n;

    for (n = 0; p < end; p += d->bLength) 
    {
        d = (usb_interface_descriptor_t *)p;
        if (p + d->bLength <= end && d->bDescriptorType == UDESC_INTERFACE &&
            d->bInterfaceNumber == ifaceno)
        {
            n++;
        }
    }
    return (n);
}

int_t usbd_get_interface_altindex(usbd_interface_handle iface)
{
    return (iface->altindex);
}

result_t usbd_get_interface(usbd_interface_handle iface, uint8_t  *aiface)
{
    usb_device_request_t req;

    req.bmRequestType = UT_READ_INTERFACE;
    req.bRequest = UR_GET_INTERFACE;
    USETW(req.wValue, 0);
    USETW(req.wIndex, iface->idesc->bInterfaceNumber);
    USETW(req.wLength, 1);
    return (usbd_do_request(iface->device, &req, aiface));
}

#ifdef CONFIG_JOTG
usb_otg_descriptor_t *usbd_get_otg_descriptor(usbd_device_handle dev)
{
    char *p = (char *)dev->default_cdesc;
    char *end; 
    usb_otg_descriptor_t *d = NULL;

    if (!p)
        goto Exit;

    end = p + UGETW(dev->default_cdesc->wTotalLength);

    for (; p < end; p += d->bLength) 
    {
        d = (usb_otg_descriptor_t *)p;
        if (p + d->bLength <= end && d->bDescriptorType == UDESC_OTG)
            break;
    }

    if (p >= end)
        d = NULL;
Exit:
    return d;
}
#endif

/*** Internal routines ***/

/* Dequeue all pipe operations */
static void usbd_ar_pipe(usbd_pipe_handle pipe)
{
    usbd_xfer_handle xfer;

    DBG_V(DHOST_USBDI, ("usbd_ar_pipe: pipe=%p\n", pipe));
#ifdef USB_DEBUG
    if (DBG_GET_LEVEL(DHOST_USBDI) >= DL_EX_VERBOSE)
        usbd_dump_queue(pipe);
#endif
    pipe->repeat = 0;
    
    if (!TAILQ_FIRST(&pipe->queue))
	return;
    
    pipe->aborting = 1;

    /* Abort the currently running xfer */
    pipe->methods->abort(TAILQ_FIRST(&pipe->queue), UWE_ABORTED);

    /* Handle the rest of the transfers */
    while ((xfer = TAILQ_FIRST(&pipe->queue)) != NULL) 
    {
        DBG_V(DHOST_USBDI, ("usbd_ar_pipe: pipe=%p xfer=%p (methods=%p)\n",
            pipe, xfer, pipe->methods));

	/* If a pipe has a transfer method we must notify it about all aborts */
	if (pipe->methods->transfer)
	{
	    /* Make the HC abort it (and invoke the callback). */
	    pipe->methods->abort(xfer, UWE_ABORTED);
	}
	else
	{
	    xfer->status = UWE_ABORTED;
	    usb_transfer_complete(xfer);
	}
    }
    
    pipe->aborting = 0;
}

void usb_transfer_complete(usbd_xfer_handle xfer)
{
    usbd_pipe_handle pipe = xfer->pipe;
    int_t sync = xfer->flags & USBD_SYNCHRONOUS;
    int_t erred = xfer->status == UWE_ABORTED || 
        xfer->status == UWE_TIMEDOUT;
    int_t repeat = pipe->repeat;
    int_t polling;

    DBG_X(DHOST_USBDI, ("usb_transfer_complete: pipe=%p xfer=%p status=%d "
        "actlen=%ld\n", pipe, xfer, xfer->status, xfer->actlen));

    KASSERT(pipe, ("usbd_transfer_cb: pipe==0, xfer=%p\n", xfer));

    /* Stop the timeout task */
    timeout_task_stop(xfer);
  
    /* Check that the abort didn't run already */
    if (!(xfer->rqflags & URQ_SCHEDULED))
    {
        DBG_W(DHOST_USBDI, ("USBDI: Transfer completion after timeout "
            "task already ran\n"));
        return;
    }
 
    xfer->rqflags &= ~URQ_SCHEDULED;
   
    polling = pipe->device->bus->use_polling;
    if (polling)
        pipe->running = 0;

    if (xfer->status == UWE_IO && repeat)
        repeat = pipe->repeat = 0; /* Stop reposting on error */

    /* Update the data buffer */
    usbd_buffer_finalize(xfer, !repeat);
    
    if (!repeat)
    {
        KASSERT(xfer == TAILQ_FIRST(&pipe->queue),
            ("usb_transfer_complete: bad dequeue %p != %p\n",
                xfer, TAILQ_FIRST(&pipe->queue)));
        
        TAILQ_REMOVE_HEAD(&pipe->queue, next);
    }
    DBG_X(DHOST_USBDI,("usb_transfer_complete: repeat=%d new head=%p\n",
        repeat, TAILQ_FIRST(&pipe->queue)));

    xfer->done = 1;
    if (!xfer->status && xfer->actlen < xfer->length &&
        !(xfer->flags & USBD_SHORT_XFER_OK)) 
    {
        DBG_W(DHOST_USBDI, ("usbd_transfer_cb: short transfer "
            "%ld<%ld\n", xfer->actlen, xfer->length));
        xfer->status = UWE_SHORT;
    }

    if (xfer->callback)
        xfer->callback(xfer, xfer->priv, xfer->status);

    if (pipe->methods->done)
        pipe->methods->done(xfer);

    if (sync && !polling)
        jwakeup(xfer->sleep_handle);

#ifdef SINGLE_THREADED
    /* We must let the pipe drain naturally even if there are errors */
    erred = 0;
#endif
    if (!repeat) 
    {
        if (erred && pipe->iface != NULL)       /* not control pipe */
            pipe->running = 0;
        else
            usbd_start_next(pipe);
    }
    else
    {
        /* Restart timeout task */
        timeout_task_start(xfer);

        xfer->rqflags |= URQ_SCHEDULED;
    }

    if (xfer->release)
        xfer->release(xfer, xfer->priv);
}

#ifdef CONFIG_JOTG
static bool_t usbd_is_pipe_enabled(usbd_pipe_handle pipe)
{
    usbd_bus_handle bus = pipe->device->bus;
    usbd_device_handle root_hub = pipe->device->bus->root_hub;
    usbd_device_handle dev; 
    uint8_t otg_port = pipe->device->bus->otg_port;
    bool_t is_enabled = 1;

    /* If there is no OTG port then the pipe is always enabled */
    if (!otg_port)
        goto Exit;

    KASSERT(bus->methods->is_otg_host_enabled, ("Controller is part of OTG and "
        "is_otg_host_enabled callback is not implemented\n"));

    /* If part of OTG and Host enabled then pipe is always enabled */
    if (bus->methods->is_otg_host_enabled(bus))
        goto Exit;

    /* If root_hub == 0 it means that we are attaching it */
    if (!root_hub || pipe->device == root_hub)
        goto Exit;

    /* We need to figure out if the device is connected to the OTG port
     * (directly or through hubs) */

    /* Go through the device tree and find the device/hub connected to the root
     * hub */
    for(dev = pipe->device; dev->myhub != root_hub; dev = dev->myhub)
        ;
    /* If the device is connected to the OTG port then the pipe is disabled */
    if (root_hub->hub->ports[otg_port - 1].device == dev)
        is_enabled = 0;

Exit:

    DBG_X(DHCD_TRANSFER, ("ehci_is_pipe_enabled: pipe 0x%x is %s\n", pipe,
        ((is_enabled)? "enabled" : "disabled")));

    return is_enabled;    
}
#endif

result_t usb_insert_transfer(usbd_xfer_handle xfer)
{
    usbd_pipe_handle pipe = xfer->pipe;
    usbd_bus_handle bus = pipe->device->bus;
    result_t err;

    if (!bus->methods->is_active(bus))
        return UWE_ABORTED;

#ifdef CONFIG_JOTG
    if (!usbd_is_pipe_enabled(pipe))
        return UWE_ABORTED;
#endif

    DBG_X(DHOST_USBDI,("usb_insert_transfer: pipe=%p running=%d "
        "timeout=%ld\n", pipe, pipe->running, xfer->timeout));

    TAILQ_INSERT_TAIL(&pipe->queue, xfer, next);

    xfer->rqflags |= URQ_SCHEDULED;

    if (pipe->running)
        err = UWE_INPROGRESS;
    else 
    {
        pipe->running = 1;
        err = UWE_OK;
    }
    return (err);
}

void usbd_start_next(usbd_pipe_handle pipe)
{
    usbd_xfer_handle xfer;
    result_t err;

    KASSERT(pipe, ("USBDI: pipe == NULL\n"));
    KASSERT(pipe->methods, ("USBDI: pipe=%p no methods\n", pipe));
    KASSERT(pipe->methods->start, ("USBDI: pipe=%p no start method\n", pipe));

    /* Get next request in queue. */
    xfer = TAILQ_FIRST(&pipe->queue);
    DBG_X(DHOST_USBDI, ("usbd_start_next: pipe=%p, xfer=%p\n", pipe, xfer));
    if (xfer == NULL) 
    {
        pipe->running = 0;
    }
    else
    {
        err = pipe->methods->start(xfer);
        if (err != UWE_INPROGRESS) 
        {
            jprintf("usbd_start_next: error=%d\n", err);
            pipe->running = 0;
        }
        else
        {
            /* Schedule timeout task */
            timeout_task_start(xfer);
        }
    }
}

result_t usbd_do_request(usbd_device_handle dev, usb_device_request_t *req,
    void *data)
{
    return (usbd_do_request_flags(dev, req, data, 0, 0,
        USBD_DEFAULT_TIMEOUT));
}

result_t usbd_do_request_flags(usbd_device_handle dev, 
    usb_device_request_t *req, void *data, uint16_t flags, uint32_t *actlen, 
    uint32_t timeout)
{
    return (usbd_do_request_flags_pipe(dev, dev->default_pipe, req,
        data, flags, actlen, timeout));
}

result_t usbd_do_request_flags_pipe(usbd_device_handle dev, 
    usbd_pipe_handle pipe, usb_device_request_t *req, void *data, 
    uint16_t flags, uint32_t *actlen, uint32_t timeout)
{
    usbd_xfer_handle xfer;
    result_t err;
    mem_desc_t mem_desc;

    dev->ctrl_xfer_count++;
    xfer = usbd_alloc_xfer(dev);
    if (xfer == NULL)
    {
        err = UWE_NOMEM;
        goto bad;
    }

    MEM_DESC_SET(&mem_desc, data, 0, NULL);
    
    usbd_setup_default_xfer(xfer, dev, 0, timeout, req, &mem_desc,
        UGETW(req->wLength), flags, 0);
    
    xfer->pipe = pipe;
    err = usbd_sync_transfer(xfer);

#ifdef DEBUG 
    if (xfer->actlen > xfer->length)
    {
        DBG_E(DHOST_USBDI, ("usbd_do_request: overrun addr=%d type=0x%02x "
            "req=0x %02x val=%d index=%d rlen=%d length=%ld actlen=%ld\n",
            dev->address, xfer->request.bmRequestType,
            xfer->request.bRequest, UGETW(xfer->request.wValue),
            UGETW(xfer->request.wIndex),
            UGETW(xfer->request.wLength),
            xfer->length, xfer->actlen));
    }
#endif

    if (actlen != NULL)
        *actlen = xfer->actlen;
    if (err == UWE_STALLED)
    {
        /*
         * The control endpoint has stalled.  Control endpoints
         * should not halt, but some may do so anyway so clear
         * any halt condition.
         */
        usb_device_request_t treq;
        usb_status_t status;
        uint16_t s;
        result_t nerr;

        treq.bmRequestType = UT_READ_ENDPOINT;
        treq.bRequest = UR_GET_STATUS;
        USETW(treq.wValue, 0);
        USETW(treq.wIndex, 0);
        USETW(treq.wLength, USB_STATUS_SIZE);
        
        MEM_DESC_SET(&mem_desc, (void *)&status, 0, NULL);
        usbd_setup_default_xfer(xfer, dev, 0, USBD_DEFAULT_TIMEOUT, &treq, 
            &mem_desc, USB_STATUS_SIZE, 0, 0);

        nerr = usbd_sync_transfer(xfer);
        if (nerr)
            goto bad;

        s = UGETW(status.wStatus);
        DBG_V(DHOST_USBDI, ("usbd_do_request: status = 0x%04x\n", s));
         if (!(s & UES_HALT))
            goto bad;

        treq.bmRequestType = UT_WRITE_ENDPOINT;
        treq.bRequest = UR_CLEAR_FEATURE;
        USETW(treq.wValue, UF_ENDPOINT_HALT);
        USETW(treq.wIndex, 0);
        USETW(treq.wLength, 0);

        MEM_DESC_SET(&mem_desc, (void *)&status, 0, NULL);
        usbd_setup_default_xfer(xfer, dev, 0, USBD_DEFAULT_TIMEOUT, &treq,
            &mem_desc, 0, 0, 0);

        nerr = usbd_sync_transfer(xfer);
        if (nerr)
            goto bad;
    }

bad:
    if (xfer)
        usbd_free_xfer(xfer);
    dev->ctrl_xfer_count--;
    return (err);
}

void usbd_do_request_async_cb(usbd_xfer_handle xfer, usbd_private_handle priv,
    result_t status)
{
#ifdef DEBUG
    if (xfer->actlen > xfer->length)
        DBG_E(DHOST_USBDI, ("usbd_do_request: overrun addr=%d type=0x%02x "
            "req=0x %02x val=%d index=%d rlen=%d length=%ld actlen=%ld\n",
            xfer->pipe->device->address,
            xfer->request.bmRequestType,
            xfer->request.bRequest, UGETW(xfer->request.wValue),
            UGETW(xfer->request.wIndex),
            UGETW(xfer->request.wLength),
            xfer->length, xfer->actlen));
#endif
    UNUSED_VAR(status);
    UNUSED_VAR(priv);
    jfree(xfer->class_buffer);
    usbd_free_xfer(xfer);
}

/*
 * Execute a request without waiting for completion.
 * Can be used from interrupt context.
 */
result_t usbd_do_request_async(usbd_device_handle dev, 
    usb_device_request_t *req, void *data)
{
    usbd_xfer_handle xfer = NULL;
    result_t err = UWE_OK;

    xfer = usbd_alloc_xfer(dev);
    if (!xfer)
        return UWE_NOMEM;

    xfer->class_buffer = jmalloc(sizeof(mem_desc_t), 0);
    if (!xfer->class_buffer)
    {
        err = UWE_NOMEM;
        goto Error;
    }

    MEM_DESC_SET(xfer->class_buffer, data, 0, NULL);

    usbd_setup_default_xfer(xfer, dev, 0, USBD_DEFAULT_TIMEOUT, req,
        xfer->class_buffer, UGETW(req->wLength), 0, usbd_do_request_async_cb);

    err = usbd_transfer(xfer);
    if (err != UWE_INPROGRESS && err) 
        goto Error;

    return UWE_OK;

Error:
    if (xfer)
    {
        if (xfer->class_buffer)
            jfree(xfer->class_buffer);

        usbd_free_xfer(xfer);
    }

    return (err);
}

const struct usbd_quirks *usbd_get_quirks(usbd_device_handle dev)
{
    KASSERT(dev, ("usbd_get_quirks: dev == NULL\n"));
    return (dev->quirks);
}

usb_endpoint_descriptor_t *usbd_get_endpoint_descriptor(
    usbd_interface_handle iface, uint8_t  address)
{
    struct usbd_endpoint *ep;
    int_t i;

    for (i = 0; i < iface->idesc->bNumEndpoints; i++) 
    {
        ep = &iface->endpoints[i];
        if (ep->edesc->bEndpointAddress == address)
            return (iface->endpoints[i].edesc);
    }
    return (0);
}

jmsleep_h usbd_xfer_get_sleep_h(usbd_xfer_handle xfer)
{
    return xfer->sleep_handle;
}

/**
 * Function name:  usbd_get_frame_number
 * Description:    Read current USB frame number
 * Parameters:
 *     @dev:          (IN) device handle
 *     @frame_number: (OUT) frame number
 *
 * Return value:   0 for success, or an error code
 * Scope:          Global
 **/
result_t usbd_get_frame_number(usbd_device_handle dev, uint16_t *frame_number)
{
    if (dev->bus->methods->get_frame_number)
    {
        *frame_number = dev->bus->methods->get_frame_number(dev->bus);

        return UWE_OK;
    }
    return UWE_NOTSUP;
}

