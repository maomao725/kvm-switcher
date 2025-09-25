#ifndef _SWITCHLOGIC_H
#define _SWITCHLOGIC_H

void USBSW_Init(void);
void USBSW_ToA(void);
void USBSW_ToB(void);
void USBHUB_Reset(void);

void VideoSW_Init(void);
void VideoSW_ToA(void);
void VideoSW_ToB(void);

void AllSW_Init(void);
void AllSW_ToA(void);
void AllSW_ToB(void);

#endif /* _SWITCHLOGIC_H */
