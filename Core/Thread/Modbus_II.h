/**
******************************************************************************
* @file    		Modbus_II.h
* @brief   		Modbus_II
*
*
* @author			WQG
* @versions   v1.0
* @date   		2025-8-27
******************************************************************************
*/
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MODBUS_II_H__
#define __MODBUS_II_H__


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
extern void Modbus_II_SerialWrite(unsigned char *buff,int length);

extern void Modbus_II_UART_Send(uint8_t* p_buff, uint8_t len);
//串口发送接口
extern void Modbus_II_Read_Data_Bit(unsigned char vaule);

extern void Modbus_II_MsTimeout(void);

//接收中断调用
extern void Modbus_II_IRQ_CallBack(uint8_t data);

//-------------------  Modbus 配置初始化 ----------------------------
extern void Modbus_II_Config_Init(void);

//------------------- 接收处理函数 ----------------------------
extern void Modbus_II_Handler(void);

/* Private defines -----------------------------------------------------------*/


#ifdef __cplusplus
}
#endif

#endif /* __MODBUS_II_H__ */

