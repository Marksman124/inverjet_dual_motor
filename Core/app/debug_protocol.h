/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    debug_protocol.h
  * @brief   This file contains all the function prototypes for
  *          the debug_protocol.c file
  ******************************************************************************
  */
/* USER CODE END Header */
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __DEBUG_PROTOCOL_H__
#define __DEBUG_PROTOCOL_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "modbus.h"
#include <stdio.h>
#include "macro_definition.h"				// 统一宏定义

/* Exported macro ------------------------------------------------------------*/
#define DEBUG_PROTOCOL_RX_MAX			1200
#define DEBUG_PROTOCOL_TX_MAX			1200


extern uint8_t Debug_Send_Buffer[DEBUG_PROTOCOL_TX_MAX];

extern uint8_t Debug_Read_Buffer[DEBUG_PROTOCOL_RX_MAX];

extern uint32_t Print_Flag_Position;

/* Exported functions prototypes ---------------------------------------------*/

void Add_Ctrl_Log(void);

void UART_Send_Debug(uint8_t * p_buff, uint8_t len);

void Main_Modbus_Send(uint8_t * p_buff, uint16_t len);

void Main_Modbus_Send_Auto_Run(uint8_t addr);

void Debug_Protocol_Init(void);
// 重启
void Debug_Usart_Restar(void);
	
//读 参数
void Rs485_Main_Read_Parameter(uint8_t addr);

//读 按键板 版本  MB_KEYBOARD_SOFTWARE_VERSION_HIGH
void Rs485_Main_Read_KeyBoard_Version(void);

//下发 参数
void Rs485_Main_Send_Parameter(uint8_t addr);
	
void Rs485_Main_Output_Control(uint8_t addr);

//读 故障位
void Rs485_Main_Read_sysFault(uint8_t addr);
//读 故障位 + 中控控制
void Rs485_Main_Read_InputBuffer(uint8_t addr);
// 读 信息
void Rs485_Main_Read_Info(uint8_t addr);
// 读 版本
void Rs485_Main_Read_Version(uint8_t addr);
// 读 中控控制
void Rs485_Main_Read_Ctrl(uint8_t addr);
// 获取 LED状态 
void get_led_shate_buffer(uint8_t* p_buf );
// 读 按键值
void Rs485_Main_Read_KeyVaule(void);
// 写 灯状态
void Rs485_Main_Write_LedVaule(void);
// 写 控制命令
void Rs485_Main_Write_CmdVaule(uint8_t addr, uint16_t cmd);


// 接收数据
void Rs485_Main_IRQ_CallBack(uint8_t data);

#ifdef FREEROTS_TASK_REQUEST_MAIN_RS485
// 处理
void Rs485_Main_Handler(void);
#endif
// 下发指令集
void Rs485_Main_Tasker(void);
//
void Rs485_Main_Send_OTA_Size(uint8_t addr,  uint16_t size);
//发送数据
void Rs485_Main_Send_OTA_File(uint8_t addr, uint8_t* buf, uint16_t len);


void Freertos_TaskSuspend_Rs485_Main(void);

void Freertos_TaskResume_Rs485_Main(void);
	
void Main_RS485_Read_Timer_Clean(void);

// 定义DEBUG_PRINT宏，用于条件编译调试信息
//#define DEBUG_PRINT(format, ...) 	sprintf((char *)debug_buffer,format, __VA_ARGS__);UART_Send_Debug(debug_buffer,strlen((char *)debug_buffer))
#define DEBUG_PRINT(format, ...)


#ifdef __cplusplus
}
#endif

#endif /* __DEBUG_PROTOCOL_H__ */

