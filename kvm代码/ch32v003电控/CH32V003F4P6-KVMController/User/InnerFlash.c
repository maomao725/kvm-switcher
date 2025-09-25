#include "debug.h"
#include "ch32v00x.h"


#define DATA_FLASH_ADDR  (0x08003C00)  // FLASH最后一页起始地址 (16KB Code Flash, 从0x0800 0000开始)

#define FLASH_START_ADDR  0x08000000
#define FLASH_SIZE        0x4000     // 16KB
#define PAGE_SIZE         0x400      // 1KB
#define LAST_PAGE_ADDR    (FLASH_START_ADDR + FLASH_SIZE - PAGE_SIZE) // 0x08003C00
#define LAST_WORD_ADDR    (FLASH_START_ADDR + FLASH_SIZE - 4)         // 0x08003FFC

// 写入数据
// 参数：
// 写入地址偏移量offset：必须4字节对齐（offset范围0-1023，offset可取：0, 4, 8, ..., 1020）
// 写入数据data：必须是32位（1字word=4字节byte）
// 如果写入数据不是32位，比如是1byte：0x01，要强转(uint32_t)0x01，如果offset取1020，
// 实际这一字节写入到最低字节（1020），这4字节的其他（擦一页后在写入1020这一字节，1021 22 23都不变，都为0x00）
// 返回值：
// 返回值0：表示错误----地址越界（offset大于1023）或没有对齐4字节（比如offset以十进制1等结尾）
// 返回值1：表示写入程序正常结束
// 返回值2：表示错误----flash页擦除失败
u8 Flash_WriteData(uint32_t offset, uint32_t data) 
{
    uint32_t addr = DATA_FLASH_ADDR + offset;
    
    // 1. 检查地址有效性
    if(addr >= 0x08004000 || (addr & 0x3) != 0) 
    {
        return 0;  // 地址越界或未对齐
    }
    
    // 2. 关闭中断
    __disable_irq();
    
    // 3. 解锁FLASH
    FLASH->KEYR = 0x45670123;
    FLASH->KEYR = 0xCDEF89AB;
    
    // 4. 等待空闲
    while(FLASH->STATR & FLASH_STATR_BSY);
    
    // 5. 强制擦除整个页
    // 计算页起始地址（1KB对齐）
    uint32_t page_addr = addr & 0xFFFFFC00;
    // 执行页擦除
    FLASH->CTLR |= FLASH_CTLR_PER;
    FLASH->ADDR = page_addr;  // 设置页起始地址
    FLASH->CTLR |= FLASH_CTLR_STRT;
    while(FLASH->STATR & FLASH_STATR_BSY);
    FLASH->CTLR &= ~FLASH_CTLR_PER;
    // 添加擦除验证 (重要!)
    if (*(volatile uint32_t*)page_addr != 0xFFFFFFFF) 
    {
        FLASH->CTLR &= ~FLASH_CTLR_PER;
        FLASH->CTLR |= FLASH_CTLR_LOCK;
        __enable_irq();
        return 2;  // 擦除失败
    }
    
    // 6. 写入数据
    FLASH->CTLR |= FLASH_CTLR_PG;
    *(volatile uint32_t*)addr = data;
    while(FLASH->STATR & FLASH_STATR_BSY);
    FLASH->CTLR &= ~FLASH_CTLR_PG;
    
    // 7. 锁定FLASH
    FLASH->CTLR |= FLASH_CTLR_LOCK;
    
    // 8. 开启中断
    __enable_irq();
    return 1;
}

// 读取数据（固定code flash的最后一页）
// 偏移量offset（0-1023），偏移量必须对齐4字节（offset可取：0, 4, 8, ..., 1020）
uint8_t Flash_ReadByte(uint32_t offset) {
    // 检查偏移量是否有效
    if(offset >= 1024) {
        return 0;  // 返回0表示错误
    }
    
    // 计算实际地址
    uint32_t addr = DATA_FLASH_ADDR + offset;
    
    // 直接读取字节数据
    return *(volatile uint8_t*)addr;
}

// 从Flash最后一页读取一个32位字
// offset 字偏移量 (必须4字节对齐：0, 4, 8...1020)
// 返回值0：对齐错误
// 返回值：正常为读取到的uint32_t（一word数据）
uint32_t Flash_ReadWord(uint32_t offset) {
    // 检查偏移量是否有效且对齐
    if(offset >= 1024 || (offset & 0x3) != 0) {
        return 0;  // 返回0表示错误
    }
    
    // 计算实际地址
    uint32_t addr = DATA_FLASH_ADDR + offset;
    
    // 读取32位数据
    return *(volatile uint32_t*)addr;
}