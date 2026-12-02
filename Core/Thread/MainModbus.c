/**
******************************************************************************
* @file				MainModbus.c
* @brief			MainModbus 
*
* @author			WQG
* @versions		v1.0
* @date				2025-7-16
******************************************************************************
*/

/* Includes ------------------------------------------------------------------*/
#include "MainModbus.h"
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
uint8_t Main_Uart_Read_Buffer;
//声明一个对
ModbusSlaveObj_t Ms_Main_Modbus;

static uint16_t Main_Modbus_Timer_cnt = 0;
//串口接对象
/* Private function prototypes -----------------------------------------------*/


/* Private user code ---------------------------------------------------------*/
//串口发送接口
void MainModbus_SerialWrite(unsigned char *buff,int length)
{
	HAL_GPIO_WritePin(Main_RS485_EN_GPIO_Port, Main_RS485_EN_Pin, GPIO_PIN_SET);
	HAL_UART_Transmit(&huart4,buff,length,UART_TRANSMIT_TIMEOUT_MS(length));
	HAL_GPIO_WritePin(Main_RS485_EN_GPIO_Port, Main_RS485_EN_Pin, GPIO_PIN_RESET);
}

//-------------------- 发送----------------------------
void MainModbus_UART_Send(uint8_t* p_buff, uint8_t len)
{
	HAL_GPIO_WritePin(Main_RS485_EN_GPIO_Port, Main_RS485_EN_Pin, GPIO_PIN_SET);
	HAL_UART_Transmit(&huart4, p_buff, len, UART_TRANSMIT_TIMEOUT_MS(len));
	HAL_GPIO_WritePin(Main_RS485_EN_GPIO_Port, Main_RS485_EN_Pin, GPIO_PIN_RESET);
}
//串口接收
void MainModbus_Read_Data_Bit(unsigned char vaule)
{
	if(Ms_Main_Modbus.rxWriteLock)
	{
			return;
	}

	Ms_Main_Modbus.rxTimerEnable = 1;
	Ms_Main_Modbus.rxTimerCnt = 0;

	Ms_Main_Modbus.rxBuff[Ms_Main_Modbus.rxWriteIdx] =vaule;
	if(Ms_Main_Modbus.rxWriteIdx < (MODBUS_SLAVE_TX_RX_MAX_LEN - 1))
	{
			Ms_Main_Modbus.rxWriteIdx++;
	}
	else
	{
		Ms_Main_Modbus.rxWriteIdx = 0;
	}
		
}

//中断调用
void MainModbus_IRQ_CallBack(uint8_t data)
{
	Main_Uart_Read_Buffer = data;
	MsSerialRead(&Ms_Main_Modbus,&Main_Uart_Read_Buffer,1);
	
	Main_Modbus_Timer_cnt = 0;
	//通讯故障 恢复
	ReSet_Motor_Fault_State(E204_MAIN_RS485_LOSS);
}

//================= 接口 ================================


//------------------- 蓝牙 Modbus 配置初始化----------------------------
void MainModbus_Config_Init(void)
{
	//初始化
#ifdef EXTERNAL_EMBED_HOME_SCREEN
	Main_Modbus_Adapter_Slave_Addr = Get_Modbus_Adapter_Addr();
	MsInit(&Ms_Main_Modbus,Main_Modbus_Adapter_Slave_Addr,2,MainModbus_SerialWrite);
	//设置01寄存器的参数,
	//MsConfigureRegister(&Ms_Main_Modbus,0x01,buff01,sizeof(buff01));
	//MsConfigureRegister(&Ms_Main_Modbus,0x0F,buff01,sizeof(buff01));
	MsConfigureRegister(&Ms_Main_Modbus,0x03,Get_DataAddr_Pointer(MB_FUNC_READ_HOLDING_REGISTER,0),REG_HOLDING_NREGS);
	MsConfigureRegister(&Ms_Main_Modbus,0x04,Get_DataAddr_Pointer(MB_FUNC_READ_INPUT_REGISTER,0),REG_INPUT_NREGS);
	MsConfigureRegister(&Ms_Main_Modbus,0x06,Get_DataAddr_Pointer(MB_FUNC_READ_HOLDING_REGISTER,0),REG_HOLDING_NREGS);
	MsConfigureRegister(&Ms_Main_Modbus,0x10,Get_DataAddr_Pointer(MB_FUNC_READ_HOLDING_REGISTER,0),REG_HOLDING_NREGS);
	MsConfigureRegister(&Ms_Main_Modbus,0x05,Get_DataAddr_Pointer(MB_FUNC_READ_HOLDING_REGISTER,0),REG_HOLDING_NREGS);
#endif
	memset(Get_DataAddr_Pointer(MB_FUNC_READ_INPUT_REGISTER,MB_SYSTEM_WORKING_MODE), 0xFF, 0x0E);
}
/*******************************************************************************
*功能：超时计数，放到定时器中运行，一般放刿ms中断足够满足要求
*/
void MainModbus_MsTimeout(void)
{
	MsTimeout(&Ms_Main_Modbus);
}

//------------------- 处理函数 ----------------------------
void MainModbus_Handler(void)
{

	if( HAL_UART_Receive_IT(&huart4, (uint8_t *)aRxBuffer4, 1)!= HAL_OK)
	{
	 __HAL_UART_ENABLE_IT(&huart4, UART_IT_ERR);
	}
	
	// ===================  通讯故障
#ifndef SYSTEM_DEBUG_MODE
	Main_Modbus_Timer_cnt ++;
	if(Main_Modbus_Timer_cnt > FAULT_RS485_MAIN_LOSS_TIME)
	{
		Set_Motor_Fault_State( E204_MAIN_RS485_LOSS );							//驱动板 通讯故障
	}
#endif
	
	MsProcess(&Ms_Main_Modbus);
}




