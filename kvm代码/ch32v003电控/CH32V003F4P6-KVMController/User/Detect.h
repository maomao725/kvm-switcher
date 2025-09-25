#ifndef __DETECT_H
#define __DETECT_H

void Key_SW_Init(void);
u8 Key_SW_Read(void);
void Key_Scan_n_Action(void);
void CI33T_Init_Step1(void);
void CI33T_Init_Step2(void);
void CI33T_Scan_n_Action(void);

#endif  /* __DETECT_H */
