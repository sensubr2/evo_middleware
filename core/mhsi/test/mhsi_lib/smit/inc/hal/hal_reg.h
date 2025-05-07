/*******************************************************************************
* Copyright (C), 2003-2011, Shenzhen State Micro Technology Co., Ltd.(SMiT)
*                        All rights reserved
* File name:    hal_reg.h
* Author:       Jollen Wang
* Version:      1.0
* Date:         2011-11-18
* Description:  SM1670 common module registers definition header file
* History:
*               Jollen 2011-11-18  v1.0 created
*******************************************************************************/

#ifndef __HAL_REG_H
#define __HAL_REG_H

#ifdef __cplusplus
extern "C"{
#endif

//register address base
#define SCTRL_REG_ADDR_BASE     0x40000000

/***********************SYS_CTRL module registers definition*******************/
#define SCTRL_PASSWORD          (SCTRL_REG_ADDR_BASE + 0x00)  //访问口里寄存器
#define SCTRL_PLL_CR            (SCTRL_REG_ADDR_BASE + 0x04)  //PLL控制寄存器
#define SCTRL_CLK_DIV           (SCTRL_REG_ADDR_BASE + 0x08)  //时钟分频系数寄存器
#define SCTRL_SCLK_CR           (SCTRL_REG_ADDR_BASE + 0x0C)  //系统时钟控制寄存器
#define SCTRL_SYS_ISR           (SCTRL_REG_ADDR_BASE + 0x10)  //系统中断状态寄存器
#define SCTRL_SYS_IEN           (SCTRL_REG_ADDR_BASE + 0x14)  //系统中断使能寄存器
#define SCTRL_MCLK_GATE         (SCTRL_REG_ADDR_BASE + 0x18)  //模块时钟门控寄存器
#define SCTRL_MRST_CR           (SCTRL_REG_ADDR_BASE + 0x1C)  //系统复位控制寄存器
#define SCTRL_SYS_MMR           (SCTRL_REG_ADDR_BASE + 0x20)  //系统模块屏蔽寄存器

#define SCTRL_SRST_SR           (SCTRL_REG_ADDR_BASE + 0x24)  //系统复位状态寄存器
#define SCTRL_SRST_EN           (SCTRL_REG_ADDR_BASE + 0x28)  //系统复位使能寄存器
#define SCTRL_MEM_CFG           (SCTRL_REG_ADDR_BASE + 0x2C)  //存储器配置寄存器
#define SCTRL_CPU_CFG           (SCTRL_REG_ADDR_BASE + 0x30)  //CPU配置寄存器
#define SCTRL_SYSTICK_CR        (SCTRL_REG_ADDR_BASE + 0x34)  //SysTick校准数值配置寄存器

#define SCTRL_VIDL              (SCTRL_REG_ADDR_BASE + 0x38)  //Low 32bits of VID
#define SCTRL_VIDH              (SCTRL_REG_ADDR_BASE + 0x3C)  //High 32bits of VID
#define SCTRL_CHIP_IDL          (SCTRL_REG_ADDR_BASE + 0x40)  //Low 32bits of CHIP_ID
#define SCTRL_CHIP_IDH          (SCTRL_REG_ADDR_BASE + 0x44)  //High 32bits of CHIP_ID

#define SCTRL_DSA_SR            (SCTRL_REG_ADDR_BASE + 0x48)  //A总线DEFAULT SLAVE访问状态寄存器
#define SCTRL_DSA_AR            (SCTRL_REG_ADDR_BASE + 0x4C)  //A总线DEFAULT SLAVE访问地址寄存器
#define SCTRL_DSB_SR            (SCTRL_REG_ADDR_BASE + 0x50)  //B总线DEFAULT SLAVE访问状态寄存器
#define SCTRL_DSB_AR            (SCTRL_REG_ADDR_BASE + 0x54)  //B总线DEFAULT SLAVE访问地址寄存器
#define SCTRL_DSC_SR            (SCTRL_REG_ADDR_BASE + 0x58)  //C总线DEFAULT SLAVE访问状态寄存器
#define SCTRL_DSC_AR            (SCTRL_REG_ADDR_BASE + 0x5C)  //C总线DEFAULT SLAVE访问地址寄存器
#define SCTRL_SYS_MSR           (SCTRL_REG_ADDR_BASE + 0x60)

#define SCTRL_JTAG_CR           (SCTRL_REG_ADDR_BASE + 0x80)  //安全JTAG控制寄存器
#define SCTRL_JTAG_PD           (SCTRL_REG_ADDR_BASE + 0x84)  //安全JTAG密码寄存器
#define SCTRL_JTAG_SR           (SCTRL_REG_ADDR_BASE + 0x0A4) //安全JTAG状态寄存器
#define SCTRL_COM_CR            (SCTRL_REG_ADDR_BASE + 0x0A8) //系统通用配置寄存器
#define SCTRL_MSF_LR            (SCTRL_REG_ADDR_BASE + 0x0AC) //模块特殊功能锁定寄存器

#define SCTRL_TDT_CR            (SCTRL_REG_ADDR_BASE + 0x0D4) //温度检测控制寄存器
#define SCTRL_HFDT_CR           (SCTRL_REG_ADDR_BASE + 0x0D8) //高频检测控制寄存器
#define SCTRL_LFDT_CR           (SCTRL_REG_ADDR_BASE + 0x0DC) //低频检测控制寄存器
#define SCTRL_VDT_CR            (SCTRL_REG_ADDR_BASE + 0x0E0) //电压检测控制寄存器
#define SCTRL_TamperDT_CR       (SCTRL_REG_ADDR_BASE + 0x0E4) //篡改检测控制寄存器
#define SCTRL_LDT_CR            (SCTRL_REG_ADDR_BASE + 0x0E8) //光检测控制寄存器


/******************SYS_CTRL module registers mask bits*************************/
//SCTRL_PLL_CR register mask bit
#define PLL_LOCK                (0x01ul << 31)                //PLL配置LOCK位，0:允许PLL_CR参数被修改，1:不允许PLL_CR被修改
#define PLL_ACTIVE              (0x01ul << 16)                //PLL输出有效信号，0: PLL有效，1: PLL无效
#define PLL_UPDATE_REQ          (0x01ul << 15)                //PLL参数更新请求，向该位写1将更新PLL参数，当发出更新请求后，系统需要一段时间(至少1.5ms)确保PLL稳定工作，在这段时间内，系统时钟可能被自动切换到外部时钟或停止工作
#define PLL_BP                  (0x01ul << 14)                //PLL内置旁路参数
#define PLL_OD                  (0x03ul << 12)                //PLL OD参数
#define PLL_N                   (0x0Ful << 8)                 //PLL N参数
#define PLL_M                   (0xFFul << 0)                 //PLL M参数

//SCTRL_SYS_ISR register mask bit
#define DSC_INT                 (0x01uL << 20)                //C总线DEFAULT SLAVE访问指示
#define DSB_INT                 (0x01uL << 19)                //B总线DEFAULT SLAVE访问指示
#define DSA_INT                 (0x01uL << 18)                //A总线DEFAULT SLAVE访问指示

//SCTRL_SYS_IEN register mask bit
#define DSC_INT_EN              (0x01uL << 20)                //访问DEFAULT SLAVE C中断使能
#define DSB_INT_EN              (0x01uL << 19)                //访问DEFAULT SLAVE B中断使能
#define DSA_INT_EN              (0x01uL << 18)                //访问DEFAULT SLAVE A中断使能

//SCTRL_MCLK_GATE register mask bit
#define NSK_CLK_EN              (0x01uL << 8)                 //NSK模块时钟门控使能，0:门控时钟不使能，产生NSK模块时钟，1:模块时钟使能，不产生NSK模块时钟

//SCTRL_MRST_CR register mask bit
#define RESET_NSK               (0x01uL << 8)                 //复位NSK模块

//SCTRL_SRST_EN register mask bit
#define HOLD_RST                (0x01uL << 30)                //全局复位锁定，向该位写1将导致系统处于复位状态，直至上电复位或外部复位

//SCTRL_SYS_MMR register mask bit
#define ROM_MSAK                (0x01uL << 5)                 //ROM模块屏蔽位

//SCTRL_MEM_CFG register mask bit
#define MEM_LOCK                (0x01uL << 31)                //系统配置LOCK位，0:允许MEM_CFG被修改，1:不允许MEM_CFG被修改
#define AES_EN                  (0x01uL << 11)                //AES校验使能，0:AES校验不使能，1:AES校验使能
#define ECC_EN                  (0x01uL << 10)                //ECC校验使能，0:ECC校验不使能，1:ECC校验使能
#define BACKUP_EN2              (0x01uL << 9)                 //对OTP中的FUSE空间进行备份控制，该位只能写一次,0:不进行备份控制，1:进行备份控制
#define BACKUP_EN1              (0x01uL << 8)                 //对OTP中的24K空间进行备份控制，该位只能写一次,0:不进行备份控制，1:进行备份控制
#define REMAP0                  (0x01uL << 0)                 //片内向量表映射使能，0:不使能，1:使能

//SCTRL_MSF_LR register mask bit
#define NSK_LR                  (0x01uL << 8)                 //NSK模块特殊功能锁定位, 0:不锁定，1:锁定
#define ROM_LR                  (0x01uL << 5)                 //ROM模块特殊功能锁定位, 0:不锁定，1:锁定


#ifdef __cplusplus
}
#endif

#endif // __HAL_REG_H

