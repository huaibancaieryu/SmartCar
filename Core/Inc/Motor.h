#ifndef __Motor_H
#define __Motor_H



void Motor_Init(void);


void Advance_SlowSpeed(void);

void Advance_MediumSpeed(void);

void Advance_HighSpeed(void);

void Advance_FullSpeed(void);



void Recoil_SlowSpeed(void);


void Left_InPlace(void);

void Left_Turn(void);

void Recoil_Left(void);


void Right_InPlace(void);

void Right_Turn(void);

void Recoil_Right(void);


void Stop(void);



void Left_Parallel(void); //俯视X型麦轮

void Right_Parallel(void); //俯视X型麦轮

void UpperLeft_Parallel(void); //俯视X型麦轮

void UpperRight_Parallel(void); //俯视X型麦轮

void BottomLeft_Parallel(void); //俯视X型麦轮

void BottomRight_Parallel(void);//俯视X型麦轮




#endif


