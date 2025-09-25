#ifndef __INNERFLASH_H
#define __INNERFLASH_H

u8 Flash_WriteData(uint32_t offset, uint32_t data);
uint8_t Flash_ReadByte(uint32_t offset);
uint32_t Flash_ReadWord(uint32_t offset);

#endif  /* __INNERFLASH_H */
