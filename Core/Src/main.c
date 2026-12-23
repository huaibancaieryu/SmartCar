/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"
//#include "motor.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define NOT_RECEIVE    4000  // [新改动] 4 秒没收到有效指令，车轮停车，夹爪停止连调。
#define CLAW_HOLD_MS    400  // [新改动] 按住按钮 400 毫秒，舵机开始连调。
#define CLAW_REPEAT_MS  100  // [新改动] 舵机连调时，每隔 100 毫秒调 1 度。

/* [MG996] 夹爪试调角度，单位为度。装好连杆后，按实际开口大小修改下面三个数。
   这里假设角度越大，夹爪越紧。
	 到时候通过蓝牙不断发送 18、17 来观察是否角度越大，夹爪越紧。
	 如果方向相反，就从 90 度往小的方向试夹。 */
#define CLAW_OPEN_ANGLE     75   // 张开，放下方块
#define CLAW_50MM_ANGLE    100   // 夹 50 mm 大方块
#define CLAW_30MM_ANGLE    115   // 夹 30 mm 小方块
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
//int8_t Speed=0;

uint8_t RxData = 0x00;          // 接收缓冲区：存1个字节。 蓝牙

static volatile uint32_t lastCmdTick = 0;//上次按钮命令时间戳
static volatile uint8_t carMoving = 0;//小车运动状态：1（动），0（停）

/* [MG996] 等待发给手机的微调角度。有效角度是 0 到 180 度，所以选择-1 表示没有待发数据。
tim.c----static int16_t servoTargetAngle = 90;它负责记住舵机当前设定的目标角度。
*/
static volatile int16_t pendingAngle = -1; // [新改动] 主循环和串口中断都要读写待发送的角度，-1 表示没有待发角度。
static volatile int8_t clawDir = 0;        // [新改动] 夹爪状态，对应carMoving小车运动状态。1 表示连续加，-1 表示连续减，0 表示保持当前角度。
static volatile uint32_t clawStepTick = 0; // [新改动] 上次调了 1 度的时刻，只用来算下一步，不会延长蓝牙断连保护超时。
static volatile uint32_t clawWaitMs = 0;   // [新改动] 从上一步算起，要等多少毫秒才可以再调 1 度。
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
static void SendClawAngle(void); // [新改动] 先告诉编译器，后面有一个把目标角度发给手机的函数。
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */


//_1电机A，左前轮
void SetSpeedA(int16_t Speed)//有符号16位整数,所以SetSpeedA() 可以传正数、负数
{
	// Speed > 0 ：电机A正转
// Speed < 0 ：电机A反转
	if(Speed>=0)
	{
		// 正转方向
        // PA4 = 高电平，PA5 = 低电平
	    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
	    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
		
		// 设置 TIM2 通道3 的PWM比较值
        // Speed越大，高电平时间越长，电机转得越快
		__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, Speed);
	}
	
	
	else
	{// 反转方向
        // PA4 = 低电平，PA5 = 高电平
	    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
	    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
		
		// Speed是负数，但是PWM比较值不能填负数
        // 所以这里用 -Speed，把负数变成正数
		__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, -Speed);
	}
}


//_1电机B，左后轮
void SetSpeedB(int16_t Speed)
{
    if(Speed >= 0) {
			HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET); //特殊的轮子，因为装电机的朝向  
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_SET); 
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_4, Speed);
    } else {
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_SET);
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_RESET);
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_4, -Speed);
    }
}


//_2电机C，右前轮
void SetSpeedC(int16_t Speed)
{
	if(Speed>=0)
	{
		// 正转方向
        // PB4 = 高电平，PB5 = 低电平
	    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_SET);
	    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_RESET);
		
		
		__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, Speed);
	}
	
	
	else
	{// 反转方向
        
	    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_RESET);
	    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_SET);
		
		
		__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, -Speed);
	}
}

//_2电机D，右后轮
void SetSpeedD(int16_t Speed)
{
    if(Speed >= 0) {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET);   
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET); 
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_4, Speed);
    } 
		else {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET);
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_4, -Speed);
    }
}


//橡胶轮运动函数和俯视X型麦轮运动函数通用：
void Advance_SlowSpeed(void) //慢速前进（停车微调、颠簸路段）
{
    SetSpeedA(28);
    SetSpeedB(28);
    SetSpeedC(30);
    SetSpeedD(30);
	
	  carMoving = 1;
}

void Advance_MediumSpeed(void) //中速前进(平路)
{
    SetSpeedA(58);
    SetSpeedB(58);
    SetSpeedC(60);
    SetSpeedD(60);
	
	  carMoving = 1;
}

void Advance_HighSpeed(void) //高速前进(平路)
{
    SetSpeedA(83);
    SetSpeedB(83);
    SetSpeedC(85);
    SetSpeedD(85);
	
	  carMoving = 1;
}

void Advance_FullSpeed(void) //全速前进（爬坡）
{
    SetSpeedA(97);
    SetSpeedB(97);
    SetSpeedC(99);
    SetSpeedD(99);
	
	  carMoving = 1;
}


void Recoil_SlowSpeed(void) //慢速后退（停车微调）
{
    SetSpeedA(-28);
    SetSpeedB(-28);
    SetSpeedC(-30);
    SetSpeedD(-30);
	
	  carMoving = 1;
}


void Left_InPlace(void) //原地左转（停车微调）//橡胶轮和俯视X型麦轮都是一样的正负号：
{
    SetSpeedA(-30);
    SetSpeedB(-30);
    SetSpeedC(30);
    SetSpeedD(30);
	
	  carMoving = 1;
}


void Left_Turn(void) //正常左转
{
    SetSpeedA(30);
    SetSpeedB(30);
    SetSpeedC(70);
    SetSpeedD(70);
	
	  carMoving = 1;
}

//void Recoil_Left(void) //后退同时左转//橡胶轮独有参数大小不同
//{
//    SetSpeedA(-30);
//    SetSpeedB(-30);
//    SetSpeedC(-70);
//    SetSpeedD(-70);
//	
//	  carMoving = 1;
//}

void Recoil_Left(void) //后退同时左转//俯视X型麦轮独有参数大小不同
{
    SetSpeedA(-70);
    SetSpeedB(-30);
    SetSpeedC(-30);
    SetSpeedD(-70);
	
	  carMoving = 1;
}

void Right_InPlace(void) //原地右转（停车微调）
{
    SetSpeedA(30);
    SetSpeedB(30);
    SetSpeedC(-30);
    SetSpeedD(-30);
	
	  carMoving = 1;
}

void Right_Turn(void) //正常右转
{
    SetSpeedA(70);
    SetSpeedB(70);
    SetSpeedC(30);
    SetSpeedD(30);
	
	  carMoving = 1;
}

//void Recoil_Right(void) //后退同时右转//橡胶轮独有参数大小不同
//{
//    SetSpeedA(-70);
//    SetSpeedB(-70);
//    SetSpeedC(-30);
//    SetSpeedD(-30);
//	
//	  carMoving = 1;
//}

void Recoil_Right(void) //后退同时右转//俯视X型麦轮独有参数大小不同
{
    SetSpeedA(-30);
    SetSpeedB(-70);
    SetSpeedC(-70);
    SetSpeedD(-30);
	
	  carMoving = 1;
}

void Stop(void) //小车停止
{
    SetSpeedA(0);
    SetSpeedB(0);
    SetSpeedC(0);
    SetSpeedD(0);
	
	  carMoving = 0;
}


void Left_Parallel(void) //左平移//俯视X型麦轮运动函数独有正负号：
{
    SetSpeedA(-30);
    SetSpeedB(30);
    SetSpeedC(30);
    SetSpeedD(-30);
	
	  carMoving = 1;
}

//俯视X型麦轮独有运动函数：
void Right_Parallel(void) //右平移
{
    SetSpeedA(30);
    SetSpeedB(-30);
    SetSpeedC(-30);
    SetSpeedD(30);
	
	  carMoving = 1;
}

void UpperLeft_Parallel(void) //左上平移
{
    SetSpeedA(0);
    SetSpeedB(30);
    SetSpeedC(30);
    SetSpeedD(0);
	
	  carMoving = 1;
}

void UpperRight_Parallel(void) //右上平移
{
    SetSpeedA(30);
    SetSpeedB(0);
    SetSpeedC(0);
    SetSpeedD(30);
	
	  carMoving = 1;
}

void BottomLeft_Parallel(void) //左下平移
{
    SetSpeedA(-30);
    SetSpeedB(0);
    SetSpeedC(0);
    SetSpeedD(-30);
	
	  carMoving = 1;
}

void BottomRight_Parallel(void) //右下平移
{
    SetSpeedA(0);
    SetSpeedB(-30);
    SetSpeedC(-30);
    SetSpeedD(0);
	
	  carMoving = 1;
}

static void ClawStep(int8_t dir, uint32_t waitMs) { // [新改动] dir 决定舵机加还是减角度，1 是加，-1 是减。waitMs 表示下一步要等多久。
    clawDir = dir;                                 // [新改动] 记住方向，1 是加，-1 是减。
    clawStepTick = HAL_GetTick();                  // [新改动] 记住这次调角度的时间。
    clawWaitMs = waitMs;                           // [新改动] 第一步后等 400 毫秒，之后每步等 100 毫秒。
	pendingAngle = Servo_AdjustAngle(dir);         // [新改动] 舵机调 1 度，记下新的目标角度。
    if (pendingAngle == 0 || pendingAngle == 180)  // [新改动] 到达程序允许的最小或最大角度时，
			clawDir = 0;                               // [新改动] 舵机停止连调。
    SendClawAngle();                               // [新改动] 把目标角度发给手机。
}                                                  // [新改动] 本次只调 1 度。
//记住舵机的转动方向（加角度还是减角度）
//          ↓
//记住本次调节角度的时间
//          ↓
//记住下一次调节需要等待多久
//          ↓
//舵机增加1度或者减少1度
//          ↓
//记住调节后的目标角度
//          ↓
//是否已经达到0度或者180度？
//       /           \
//      是            否
//      ↓             ↓
//停止连续调节    保持转动方向
//      ↓             ↓
//      └──────┬──────┘
//             ↓
//    将目标角度发送给手机
//             ↓
//          函数结束


/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */
  uint32_t now = 0; // [新改动] 主循环用这个变量记住当前时间，单位是毫秒。
  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */
lastCmdTick = HAL_GetTick();//初始化，获取按钮命令时间戳
  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_USART1_UART_Init();
  MX_TIM1_Init();  // [MG996] 配置夹爪专用的 50 Hz 定时器。
  /* USER CODE BEGIN 2 */
	// 上电后，先让两个电机速度为0
// 刚开机先别乱动，保证安全
	SetSpeedA(0);
	SetSpeedB(0);
	
	SetSpeedC(0);
	SetSpeedD(0);

//这里的5不是在任何ARR下都固定等于5%
// 它本质上是PWM比较值CCR
// 因为我的TIM2周期ARR设置为99，那么CCR=5就是5%占空比

////	SetSpeedA(30);// 电机A %占空比.-100~100！
////	HAL_Delay(2000);
//	
//	SetSpeedA(-30);
//	HAL_Delay(2000);
////	
////	SetSpeedB(30);// 电机B %占空比。-100~100！
////	HAL_Delay(2000);
//	
//	SetSpeedB(-30);
//	HAL_Delay(2000);
//	
//	SetSpeedC(30);
//	
//	SetSpeedD(30);


// 启动 TIM2 通道3\4 的PWM输出
	HAL_TIM_PWM_Start(&htim2,TIM_CHANNEL_3);// PWMA
	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_4);// PWMB
	
	// 启动 TIM3 通道3\4 的PWM输出
	HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_3);// PWMA
	HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4);// PWMB

  /* 启动 TIM1 通道1 的PWM输出,只写(HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);也可以。
	[MG996] TIM1 的初始脉宽是 1500 微秒，上电先回到 90 度。
     PWM 只启动一次，之后定时器会自动重复输出，停车时也能保持夹爪角度。 
		 尝试启动舵机PWM
        ↓
    是否启动成功？
       /       \
     成功       失败
      ↓          ↓
继续执行程序   Error_Handler()
                 ↓
              停在死循环
							*/
  if (HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }

	//开启接收中断
	HAL_UART_Receive_IT(&huart1, &RxData, 1);
	
	

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  while (1)
  {
    if (HAL_GetTick() != now) {                    // [新改动] 每过 1 毫秒检查一次。之前uint32_t now = 0;
        HAL_NVIC_DisableIRQ(USART1_IRQn);          // [新改动] 暂停串口中断，避免 串口接收中断和主循环同时改角度。
        now = HAL_GetTick();                       // [新改动] 读现在的时间，单位是毫秒。之前uint32_t now = 0;

        if (now - lastCmdTick >= NOT_RECEIVE) {    // [新改动] 先看手机是否已满 4 秒没发来有效指令。
            if (carMoving) Stop();                 // [新改动] 车轮还在转就停车。
            clawDir = 0;                           // [新改动] 不管车轮动没动，夹爪都停止连调。
        } else if (clawDir != 0 && now - clawStepTick >= clawWaitMs) { // [新改动] 没超时、没松手，也等够了时间。
            ClawStep(clawDir, CLAW_REPEAT_MS);     // [新改动] 再调 1 度，下一步等 100 毫秒。
        }                                          // [新改动] 这次最多调 1 度。
        HAL_NVIC_EnableIRQ(USART1_IRQn);           // [新改动] 恢复串口中断，继续收发蓝牙数据。
    }                                              // [新改动] 回到主循环，不用停下来等。
//		4秒没收到有效蓝牙指令？
//          ↓
//    对 → 车轮停车，舵机停止连调
//          ↓
//    错
//          ↓
//    是否还按着加1度或减1度按钮？
//          ↓
//    是否已经等够时间？
//          ↓
//    是 → 舵机再调1度

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
/* [MG996] 把目标角度发给手机，例如 Angle=91。舵机本身没有回传实测角度。 */
static void SendClawAngle(void)
//负责把舵机的目标角度通过HC05蓝牙发送给你的手机，你就知道目前已经调到多少度了
//它可以直接读取前面定义的pendingAngle
{
    static char text[16]; 
/* 串口HAL_UART_Transmit_IT(...)在SendClawAngle函数结束后还要读这段文字，所以用 static 保留char text[16]
	数组位置	存放内容
text[0]	'A'
text[1]	'n'
text[2]	'g'
text[3]	'l'
text[4]	'e'
text[5]	'='
text[6]	'9'
text[7]	'1'
text[8]	'\r' 回车
text[9]	'\n' 换行
text[10]	'\0' 字符串结束标志*/
    int length;//保存这次需要发送的字节数量。因为串口发送函数需要知道：从哪里开始发送，一共发送多少个字节

    /* [MG996] 上一条还没发完就先返回，避免改坏正在发送的文字。
       连续按键时，每次微调都生效，串口空闲后再发最新的角度。 */
    if (pendingAngle < 0 || huart1.gState != HAL_UART_STATE_READY)
			//检查：现在有没有角度需要发送？现在串口能不能发送？||或
/*		gState 负责记录串口的一般状态和发送状态。
HAL_UART_STATE_READY	已经准备好，可以启动发送
HAL_UART_STATE_BUSY_TX	正在发送数据
HAL_UART_STATE_RESET	尚未初始化或已复位*/
    {
        return;//退出函数
    }

    length = snprintf(text, sizeof(text), "Angle=%d\r\n", pendingAngle);//把数字形式的角度转换成手机能够直接看懂的文字，并存入数组。
    // [MG996] 用中断发送，不在这里等手机收完，车轮仍能及时响应指令。
    if (HAL_UART_Transmit_IT(&huart1, (uint8_t *)text, (uint16_t)length) == HAL_OK)//使用串口中断发送数据,从 text 数组开头开始，一共发送 10 个字节
    {
        pendingAngle = -1;//发送数据成功后执行pendingAngle = -1，表示现在没有新的角度需要发送
    }
}

/* [MG996] 使用串口中断发送数据后，HAL 自动调用这里，检查有没有新的角度要发。 */
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        SendClawAngle();
    }
}

//接收完成回调（每收到1个字节，HAL自动调用这里）
	void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
			HAL_UART_Receive_IT(&huart1,&RxData,1);// 重新开启下一次接收（必须加！否则只能收一次），放到最前面，防止就点一下按钮但小车不停车
			
			// 调试：把收到的原始字节发回手机APP，看看到底是什么值
//        HAL_UART_Transmit(&huart1,&RxData,1,100);
			
        lastCmdTick = HAL_GetTick();            // [新改动] 收到有效按钮命令，车轮和夹爪都从现在重新计时。
//        if (RxData != 0x17 && RxData != 0x18)   // [新改动] 只要换成其他操作，例如松手发 05，
//            clawDir = 0;                        // [新改动] 就停止连续加减，保持当前角度。
			
        switch (RxData)
        {
            case 0x01: Advance_SlowSpeed();break;
					  case 0x02: Advance_MediumSpeed();break;
					  case 0x03: Advance_HighSpeed();break;
					  case 0x04: Recoil_Left();break;
					
            case 0x05: Stop(); break; // [新改动] 松手时上面已经停止夹爪连调，这里立刻停车，不等 4 秒。
					
					  case 0x06: Recoil_SlowSpeed();break;
					
					  case 0x07: Left_Turn();break;
					  case 0x08: Left_InPlace();break;
//					  case 0x09: Recoil_Left();break;
					  
					  case 0x0A: Right_Turn();break;
					  case 0x0B: Right_InPlace();break;
					  case 0x0C: Recoil_Right();break;
					  
					  //麦轮
					  case 0x0D: Left_Parallel();  break;
            case 0x0E: Right_Parallel(); break;
					
					  case 0x0F: UpperLeft_Parallel();  break;
            case 0x10: UpperRight_Parallel(); break;//16进制，超过16
					  case 0x11: BottomLeft_Parallel();  break;
            case 0x12: BottomRight_Parallel(); break;
						//break：退出当前 switch
						
            // [新改动] 手机用 HEX 发送，关闭自动换行。下面的夹爪指令也已经更新了上面的收信时间。
            case 0x13: Servo_SetAngle(CLAW_OPEN_ANGLE);  return; // 张开，放下方块
            case 0x14: Servo_SetAngle(CLAW_50MM_ANGLE); return; // 夹大方块
            case 0x15: Servo_SetAngle(CLAW_30MM_ANGLE); return; // 夹小方块
            case 0x16: Servo_SetAngle(90);               return; // 回中，安装舵盘时用

            case 0x17:                          // [新改动] 按下加 1 度按钮。
                if (clawDir == 1) return;       // [新改动] 已经在加，手机连发时不重复走第一步。
                ClawStep(1, CLAW_HOLD_MS);     // [新改动] 现在加 1 度，再等 400 毫秒。static void ClawStep(int8_t dir, uint32_t waitMs)
                return;                         // [新改动] 后面交给主循环，随时可以松手。
//STM32收到手机发送的17
//          ↓
//现在是否已经处于连续加1度的状态？
//       /           \
//      是            否
//      ↓             ↓
//直接退出回调    立即增加1度
//                    ↓
//              记住方向是加
//                    ↓
//              下次等待400毫秒
//                    ↓
//              向手机发送角度
//                    ↓
//                退出回调，后面交给主循环：每隔100毫秒调1度

            case 0x18:                          // [新改动] 按下减 1 度。
                if (clawDir == -1) return;      // [新改动] 已经在减，手机连发时不重复走第一步。
                ClawStep(-1, CLAW_HOLD_MS);    // [新改动] 先减 1 度，再等 400 毫秒。
                return;                         // [新改动] 后面交给主循环，随时可以松手。

            default: return; // 未知指令直接忽略
						//return：直接结束当前函数，不继续执行 switch 后面的代码
        }
    }
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
