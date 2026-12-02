/**
******************************************************************************
* @file    		MainModbus.h
* @brief   		MainModbus
*
*
* @author			WQG
* @versions   v1.0
* @date   		2025-7-16
******************************************************************************
*/
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAINMODBUS_H__
#define __MAINMODBUS_H__


#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stdint.h"

	
/* Private includes ----------------------------------------------------------*/


/* Exported types ------------------------------------------------------------*/

/* Exported constants --------------------------------------------------------*/



/* Exported macro ------------------------------------------------------------*/


/* Exported functions prototypes ---------------------------------------------*/
//串口发送接口
extern void MainModbus_SerialWrite(unsigned char *buff,int length);

extern void MainModbus_UART_Send(uint8_t* p_buff, uint8_t len);
//串口发送接口
extern void MainModbus_Read_Data_Bit(unsigned char vaule);

extern void MainModbus_MsTimeout(void);

//接收中断调用
extern void MainModbus_IRQ_CallBack(uint8_t data);

//-------------------  Modbus 配置初始化 ----------------------------
extern void MainModbus_Config_Init(void);

//------------------- 接收处理函数 ----------------------------
extern void MainModbus_Handler(void);

/* Private defines -----------------------------------------------------------*/


#ifdef __cplusplus
}
#endif

#endif /* __MAINMODBUS_H__ */

