/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    dev.h
  * @brief   This file contains all the function prototypes for
  *          the dev.c file
  ******************************************************************************
  */
/* USER CODE END Header */
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __DEV_H__
#define __DEV_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

#define __IO    volatile 
typedef __IO uint16_t vu16;

#define USER_FLASH_ADDR_START				FLASH_APP_PARAM_ADDR
#define USER_FLASH_ADDR_END					FLASH_APP_PROGRAM_ADDR

#define MODBUS_LOCAL_ADDRESS_MAX			(247)
#define MODBUS_LOCAL_ADDRESS_MIX			(1)

// 默认参数
#define MODBUS_LOCAL_ADDRESS			(21)					//	节点地址
#define MODBUS_BAUDRATE_DEFAULT			2						//	波特率

#define WIFI_BAUDRATE_DEFAULT_01			115200					//	wifi 波特率
#define WIFI_BAUDRATE_DEFAULT_02			9600						//	wifi 波特率

#define MOTOR_BAUDRATE_DEFAULT_01			115200					//	驱动板 波特率
#define MOTOR_BAUDRATE_DEFAULT_02			2400						//	驱动板 波特率

#define BT_BAUDRATE_DEFAULT						115200					//	蓝牙 波特率


extern uint16_t* p_Data_Protect_Timer;			//	

extern uint16_t* p_Local_Address;			//	本地地址
extern uint16_t Local_Address_Old;			//	本地地址 用于比较

extern uint16_t* p_Baud_Rate;					//	波特率
extern uint16_t Baud_Rate_Old;							//	波特率 用于比较

extern uint16_t* p_DeviceSoftware_Version_high;			//	软件版本 高
extern uint16_t* p_DeviceSoftware_Version_low;				//	软件版本 低

extern uint16_t* p_Software_Version_high;			//	软件版本 高
extern uint16_t* p_Software_Version_low;			//	软件版本 低

#if IS_EMBED_SYSTEM_TYPE(SYSTEM_PRODUCT_PROJECT_NAME)

extern uint16_t System_Model_Code_01 ;
extern uint16_t System_Model_Code_02 ;

extern uint32_t Embed_System_Drive_Version_01 ;
extern uint32_t Embed_System_Drive_Version_02 ;

extern uint8_t Main_Control_Board_Offline_01;
extern uint8_t Main_Control_Board_Offline_02;
#endif


#ifdef EXTERNAL_EMBED_EXTERNAL_SCREEN				// 外挂屏幕
extern uint16_t* p_Drive_Ctrl_Software_Version_high;			//	软件版本 高
extern uint16_t* p_Drive_Ctrl_Software_Version_low;				//	软件版本 低

extern uint16_t* p_Drive_Ctrl_02_Software_Version_high;			//	软件版本 高
extern uint16_t* p_Drive_Ctrl_02_Software_Version_low;				//	软件版本 低
#endif

uint32_t Dev_BaudRate_Get(uint8_t usart_num);
extern void Dev_Information_Init(void);
extern uint16_t Read_Local_Address(void);
extern uint16_t Read_Baud_Rate(void);
extern uint32_t Read_Software_Version(void);

extern uint8_t If_Data_Protect_Open(void);
extern void Data_Protect_Timer_Handler(void);

extern void Set_Local_Address(uint16_t addr);
extern void Set_Baud_Rate(uint16_t rate);
extern void Set_Software_Version(void);
extern void Disable_Usart_Receiver(uint8_t no);
extern void Dev_Check_Control_Methods( void );
// 检查是否屏蔽 1:屏蔽 0:正常
extern uint8_t Dev_Is_Control_Methods(uint16_t bit);
// 获取驱动板型号
extern void Set_Motor_Device_Protocol_Version(void);
extern uint8_t Get_Motor_Device_Protocol_Version(void);


#ifdef __cplusplus
}
#endif

#endif /* __DEV_H__ */

