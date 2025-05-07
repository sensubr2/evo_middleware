/*******************************************************************************
* Copyright (C), 2003-2013, State Micro Technology Co., Ltd.(SMiT)
*                           All rights reserved
* File name:    hal_i2c.h
* Author:       Jollen Wang
* Version:      1.0
* Date:         2013-11-08
* Description:  SM1670 I2CM HAL driver API header file
* History:
*               Jollen Wang  2013-11-08  v1.0 created
*******************************************************************************/

#ifndef __HAL_I2C_H
#define __HAL_I2C_H

#include <cyg/kernel/kapi.h>
#include "hal_common.h"

#ifdef  __cplusplus
extern "C" {
#endif

#define I2C_BUS_MAX_NAME_SIZE       32  /*current I2C bus name, on SM1670,the is only one I2C bus*/

#define I2C_USE_INTERRUPT_MOD

enum i2c_err {
    I2C_OK = 0,
    I2C_ERR_NOMEM = 0x10ul,
    I2C_ERR_NULL_POINTER,
    I2C_ERR_BUS,
    I2C_ERR_NOACK,
    I2C_ERR_TIMEOUT,
};

struct hal_i2c_cfg {
    unsigned long i2cmpr;           /*SCL速率控制*/
    unsigned long i2cmgfr;          /*glitch filtering period*/
};

struct hal_i2c_dev {
    unsigned char addr;                     /*I2C device address*/
    const char *name;                       /*current I2C device name,must ended with \0 */
    struct i2cdev_op *ops;                  /*I2C device operations*/
    struct hal_i2c_bus *i2c_bus;            /*witch I2C bus does current device belongs to*/
    struct hal_i2c_dev *next;               /*pointer to the next I2C device*/
    struct hal_i2c_dev *prev;               /*pointer to the prev I2C device*/
    void *private_data;                     /*current I2C device private data, default is NULL*/
};

struct i2cdev_op {
    int (*devreset)(struct hal_i2c_dev *i2cdev);
    int (*writebytes)(struct hal_i2c_dev *i2cdev, unsigned short offset, unsigned char *bytes, int count);
    int (*readbytes)(struct hal_i2c_dev *i2cdev, unsigned short offset, unsigned char *bytes, int count);
};

#ifdef I2C_USE_INTERRUPT_MOD
typedef void (*i2c_callback_func_t)(int msg, void *param, unsigned long count);
struct rwbuf {
    volatile unsigned long total;
    volatile unsigned long transfered;
    volatile unsigned long active;
    volatile unsigned long last;
    volatile unsigned long direction;
    unsigned char *buf;
};
#endif

struct hal_i2c_bus {
    char name[I2C_BUS_MAX_NAME_SIZE];   /*current I2C bus name, on SM1670,the is only one I2C bus*/
    struct hal_i2c_reg *reg_ptr;        /*current I2C register space ptr*/
    struct i2cbus_op   *ops;
    struct hal_i2c_dev *devlist;        /*current I2C bus device list*/
    cyg_mutex_t lock;                   /*I2C bus mutex*/
#ifdef I2C_USE_INTERRUPT_MOD
    i2c_callback_func_t callback_func;
    struct rwbuf    rwinfo;
    cyg_flag_t      read_flg;
    cyg_flag_t      write_flg;
    cyg_handle_t    intr_handle;        /*中断指针*/
    cyg_interrupt   intr;               /*中断对象返回地址*/
    int             dsr_msg;
#endif /*I2C_USE_INTERRUPT_MOD*/
};

struct i2cbus_op {
    int (*probeaddr)(struct hal_i2c_bus *i2c_bus, unsigned char addr);
};

int hal_i2c_bus_init(struct hal_i2c_cfg *cfg, char *name, struct hal_i2c_bus **i2c_bus);
int hal_i2c_bus_destroy(struct hal_i2c_bus *i2c_bus);
int hal_i2c_device_create(struct hal_i2c_bus *i2c_bus, unsigned char addr, struct hal_i2c_dev **i2cdev);
int hal_i2c_device_free(struct hal_i2c_dev *i2cdev);

int hal_i2c_reset(struct hal_i2c_dev *i2cdev);
int hal_i2c_writebytes(struct hal_i2c_dev *i2cdev, unsigned short offset, unsigned char *bytes, int count);
int hal_i2c_readbytes(struct hal_i2c_dev *i2cdev, unsigned short offset, unsigned char *bytes, int count);
int hal_i2c_probeaddr(struct hal_i2c_bus *i2c_bus, unsigned char addr);

#ifdef  __cplusplus
}
#endif

#endif // __HAL_I2C_H

