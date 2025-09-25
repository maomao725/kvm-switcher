#ifndef _API_H
#define _API_H

#define PackSize             21
#define RESP_SUCCESS         0x00    // 成功
#define RESP_ERROR           0x01    // 错误
#define RESP_INVALID_CHANNEL 0x02    // 无效通道
#define RESP_BUSY            0x03    // 忙碌
#define RESP_TIMEOUT         0x04    // 超时

typedef struct {
    uint8_t start_byte;     // 起始字节: 0xBB
    uint8_t resp_status;    // 响应状态
    uint8_t data_len;       // 数据长度
    uint8_t data[16];       // 响应数据（16字节固定）
    uint8_t checksum;       // 校验和（XOR）
    uint8_t end_byte;       // 结束字节: 0x66
} EspUartPack21B;           // 总长度: 固定21字节

void CI33T_Init(void);
uint8_t CI33T_Read(void);

#endif /* _API_H */
