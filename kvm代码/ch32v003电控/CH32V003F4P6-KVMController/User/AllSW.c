#include "debug.h"
#include "AllSW.h"

void AllSW_Init(void)
{
    USBSW_Init();
    VideoSW_Init();
    USBHUB_Reset();
}

void AllSW_ToA(void)
{
    USBSW_ToA();
    VideoSW_ToA();
}
void AllSW_ToB(void)
{
    USBSW_ToB();
    VideoSW_ToB();
}
