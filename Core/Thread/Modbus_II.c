/**
******************************************************************************
* @file				Modbus_II.c
* @brief			Modbus_II 
*
* @author			WQG
* @versions		v1.0
* @date				2025-8-27
******************************************************************************
*/

/* Includes ------------------------------------------------------------------*/
#include "Modbus_II.h"
#include "my_modbus.h"
#include "modbus.h"
#include <stdio.h>
#include "fault.h"
#include "debug_protocol.h"
/* Private includes ----------------------------------------------------------*/


/* Private typedef -----------------------------------------------------------*/


/* Private define ------------------------------------------------------------*/


/* Private macro -------------------------------------------------------------*/


/* Private variables ---------------------------------------------------------*/

//串口接收
uint8_t Modbus_II_Read_Buffer;
//声明一个对
ModbusSlaveObj_t Ms_Modbus_II;

//串口接对象
/* Private function prototypes -----------------------------------------------*/


/* Private user code ---------------------------------------------------------*/
//串口发送接口
void Modbus_II_SerialWrite(unsigned char *buff,int length)
{
	HAL_GPIO_WritePin(RS485_II_EN_GPIO_Port, RS485_II_EN_Pin, GPIO_PIN_SET);
	HAL_UART_Transmit(&huart5,buff,length,UART_TRANSMIT_TIMEOUT_MS(length));
	HAL_GPIO_WritePin(RS485_II_EN_GPIO_Port, RS485_II_EN_Pin, GPIO_PIN_RESET);
}

//-------------------- 发送----------------------------
void Modbus_II_UART_Send(uint8_t* p_buff, uint8_t len)
{
	HAL_GPIO_WritePin(RS485_II_EN_GPIO_Port, RS485_II_EN_Pin, GPIO_PIN_SET);
	HAL_UART_Transmit(&huart5, p_buff, len, UART_TRANSMIT_TIMEOUT_MS(len));
	HAL_GPIO_WritePin(RS485_II_EN_GPIO_Port, RS485_II_EN_Pin, GPIO_PIN_RESET);
}
//串口接收
void Modbus_II_Read_Data_Bit(unsigned char vaule)
{
	if(Ms_Modbus_II.rxWriteLock)
	{
			return;
	}

	Ms_Modbus_II.rxTimerEnable = 1;
	Ms_Modbus_II.rxTimerCnt = 0;

	Ms_Modbus_II.rxBuff[Ms_Modbus_II.rxWriteIdx] =vaule;
	if(Ms_Modbus_II.rxWriteIdx < (MODBUS_SLAVE_TX_RX_MAX_LEN - 1))
	{
			Ms_Modbus_II.rxWriteIdx++;
	}
	else
	{
		Ms_Modbus_II.rxWriteIdx = 0;
	}
		
}

//中断调用
void Modbus_II_IRQ_CallBack(uint8_t data)
{
	Modbus_II_Read_Buffer = data;
	MsSerialRead(&Ms_Modbus_II,&Modbus_II_Read_Buffer,1);
	
	//通讯故障 恢复
	ReSet_Motor_Fault_State(E301_WIFI_HARDWARE);
	
}

//================= 接口 ================================


//------------------- 蓝牙 Modbus 配置初始化----------------------------
void Modbus_II_Config_Init(void)
{
	//初始化
	MsInit(&Ms_Modbus_II,MAIN_MODBUS_KEY_BOARD_ADDR,2,Modbus_II_SerialWrite);
	//设置01寄存器的参数,
	//MsConfigureRegister(&Ms_Modbus_II,0x01,buff01,sizeof(buff01));
	//MsConfigureRegister(&Ms_Modbus_II,0x0F,buff01,sizeof(buff01));
	MsConfigureRegister(&Ms_Modbus_II,0x03,Get_DataAddr_Pointer(MB_FUNC_READ_HOLDING_REGISTER,0),REG_HOLDING_NREGS);
	MsConfigureRegister(&Ms_Modbus_II,0x04,Get_DataAddr_Pointer(MB_FUNC_READ_INPUT_REGISTER,0),REG_INPUT_NREGS);
	MsConfigureRegister(&Ms_Modbus_II,0x06,Get_DataAddr_Pointer(MB_FUNC_READ_HOLDING_REGISTER,0),REG_HOLDING_NREGS);
	MsConfigureRegister(&Ms_Modbus_II,0x10,Get_DataAddr_Pointer(MB_FUNC_READ_HOLDING_REGISTER,0),REG_HOLDING_NREGS);
	//MsConfigureRegister(&Ms_Modbus_II,0x05,Get_DataAddr_Pointer(MB_FUNC_READ_HOLDING_REGISTER,0),REG_HOLDING_NREGS);
	
}
/*******************************************************************************
*功能：超时计数，放到定时器中运行，一般放刿ms中断足够满足要求
*/
void Modbus_II_MsTimeout(void)
{
	MsTimeout(&Ms_Modbus_II);
}

//------------------- 处理函数 ----------------------------
void Modbus_II_Handler(void)
{

	if( HAL_UART_Receive_IT(&huart5, (uint8_t *)aRxBuffer5, 1)!= HAL_OK)
	{
	 __HAL_UART_ENABLE_IT(&huart5, UART_IT_ERR);
	}

	MsProcess(&Ms_Modbus_II);
}




