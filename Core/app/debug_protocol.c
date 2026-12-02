/**
******************************************************************************
* @file    		debug_protocol.c
* @brief			调试协议
*
*
* @author			WQG
* @versions   v2.0.2
* @date   		2024-4-10
******************************************************************************
*/
/* Includes ------------------------------------------------------------------*/
#include "debug_protocol.h"	///////////////////////	串口调试
#include "data.h"
#include "motor.h"
#include "dev.h"
#include "fault.h"
#include "my_modbus.h"
#include "down_conversion.h"
/* Private includes ----------------------------------------------------------*/

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
#if DEBUG_USART == 4
UART_HandleTypeDef* p_huart_debug = &huart4;		 //调试串口 UART句柄
#elif DEBUG_USART == 5
UART_HandleTypeDef* p_huart_debug = &huart5;
#endif


/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
uint8_t Debug_Protocol_Mode	=	0;
uint8_t Debug_Send_Buffer[DEBUG_PROTOCOL_TX_MAX];
uint8_t Debug_Read_Buffer[DEBUG_PROTOCOL_RX_MAX];

uint8_t Rs485_Main_Buffer_len=0;

uint8_t Rs485_Main_Buffer_static = 0;

uint16_t Rs485_Main_OTA_Pack_Number = 0;

//uint8_t debug_buffer[DEBUG_PROTOCOL_TX_MAX]={0};


uint32_t Print_Flag_Position = 0;
#ifdef FREEROTS_TASK_REQUEST_MAIN_RS485
static uint16_t Main_RS485_Timer_cnt = 0;
#endif
/* USER CODE END PV */

extern DMA_HandleTypeDef hdma_uart4_rx;

/* Private function prototypes -----------------------------------------------*/

/* USER CODE BEGIN PFP */



/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/

/*
******************************************************************************
Add_Ctrl_Log	

添加控制 日志

0：按键   1：wifi  2：bt
******************************************************************************
*/
void Add_Ctrl_Log(void)
{
	static uint8_t Log_Cnt = 0;
	uint16_t value=0;
	
	System_Ctrl_Mode_Type_enum mode = Get_Ctrl_Mode_Type();//控制来源

	uint8_t addr = MB_SYSTEM_LAST_KEY_VALUE + (Log_Cnt * 5);
	
	value = (uint8_t)mode | (Log_Cnt<<8) ;
	
	Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  addr,  	value);
	Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  addr+1,  * p_System_State_Machine);		// 状态机
	Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  addr+2,  * p_PMode_Now);							// 当前模式
	Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  addr+3,  * p_OP_ShowNow_Speed);				// 当前速度
	Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  addr+4,  * p_OP_ShowNow_Time);				// 当前时间
	
	if(Log_Cnt < 10)
		Log_Cnt ++;
	else
		Log_Cnt = 0;
}

void Set_Debug_Protocol_Mode(uint8_t mode)
{
	if( mode == 2)
		Debug_Protocol_Mode = 2;
	else if( mode == 1)
		Debug_Protocol_Mode = 1;
	else
		Debug_Protocol_Mode = 0;
	
	Debug_Send_Buffer[0] = 0xAA;
	Debug_Send_Buffer[1] = 0xAA;
	Debug_Send_Buffer[2] = 0x60;
	Debug_Send_Buffer[3] = 0xDE;
	Debug_Send_Buffer[4] = Debug_Protocol_Mode;
	
#ifdef DEBUG_USART
	HAL_UART_Transmit(p_huart_debug, Debug_Send_Buffer, 5,UART_TRANSMIT_TIMEOUT_MS(5)); //将收到的信息发送出去
#endif
}


void UART_Send_Debug(uint8_t * p_buff, uint8_t len)
{
#ifdef UART_PRINTF_LOG
//	if(Debug_Protocol_Mode != 1)
//		return;
	
	memset(Debug_Send_Buffer, 0, DEBUG_PROTOCOL_TX_MAX);
	//Debug_Send_Buffer[0] = cmd;
	memcpy(Debug_Send_Buffer, p_buff, len);
	// 转发至串口  用于调试
	HAL_UART_Transmit(p_huart_debug, Debug_Send_Buffer, len,UART_TRANSMIT_TIMEOUT_MS(len)); //将收到的信息发送出去

#else
	return;
#endif
}

void Main_Modbus_Send(uint8_t * p_buff, uint16_t len)
{
	HAL_GPIO_WritePin(Main_RS485_EN_GPIO_Port, Main_RS485_EN_Pin, GPIO_PIN_SET);
	HAL_UART_Transmit(p_huart_debug, p_buff, len,UART_TRANSMIT_TIMEOUT_MS(len)); //将收到的信息发送出去
	HAL_GPIO_WritePin(Main_RS485_EN_GPIO_Port, Main_RS485_EN_Pin, GPIO_PIN_RESET);
}

void Main_Modbus_Send_Auto_Run(uint8_t addr)
{
	uint8_t Buffer[8] = {0x00, 0x06, 0x00, 0x60, 0xA0, 0x70, 0xF3, 0x24};
	Buffer[0] = addr;
	
	HAL_GPIO_WritePin(Main_RS485_EN_GPIO_Port, Main_RS485_EN_Pin, GPIO_PIN_SET);
	HAL_UART_Transmit(p_huart_debug, Buffer, 8,UART_TRANSMIT_TIMEOUT_MS(8)); //将收到的信息发送出去
	HAL_GPIO_WritePin(Main_RS485_EN_GPIO_Port, Main_RS485_EN_Pin, GPIO_PIN_RESET);
}

// 初始化
void Debug_Protocol_Init(void)
{
	//__HAL_UART_ENABLE_IT(p_huart_debug, UART_IT_IDLE);//使能idle中断
	//__HAL_UART_ENABLE_IT(p_huart_debug, UART_IT_ERR);//
	
  //HAL_UARTEx_ReceiveToIdle_DMA(p_huart_debug,Debug_Read_Buffer,DEBUG_PROTOCOL_RX_MAX);//打开串口DMA接收
	//__HAL_DMA_DISABLE_IT(&hdma_uart4_rx, DMA_IT_HT);		   // 手动关闭DMA_IT_HT中断

}

// 重启
void Debug_Usart_Restar(void)
{
	if(HAL_UART_DeInit(p_huart_debug) != HAL_OK)
  {
    Error_Handler();
  }
  
  // 重新打开串口
  MX_UART4_Init();
	Debug_Protocol_Init();
}

//读 参数
void Rs485_Main_Read_Parameter(uint8_t addr)
{
	static uint8_t Buffer[8] = {0x00, 0x03, 0x00, MB_SLAVE_NODE_ADDRESS, 0x00, 0x08, 0x00, 0x00};
	Buffer[0] = addr;
	uint16_t crc_calculate;

	//crc
	crc_calculate = usMBCRC16( Buffer, 6);
	Buffer[6] = (crc_calculate & 0xFF);
	Buffer[7] = (crc_calculate >> 8);
		
	Main_Modbus_Send(Buffer, 8);

}

//读 按键板 版本  MB_KEYBOARD_SOFTWARE_VERSION_HIGH
void Rs485_Main_Read_KeyBoard_Version(void)
{
	static uint8_t Buffer[8] = {MAIN_MODBUS_KEY_BOARD_ADDR, 0x03, 0x01, 0x00, 0x00, 0x02, 0x00, 0x00};
	uint16_t crc_calculate;

	//crc
	crc_calculate = usMBCRC16( Buffer, 6);
	Buffer[6] = (crc_calculate & 0xFF);
	Buffer[7] = (crc_calculate >> 8);
		
	Main_Modbus_Send(Buffer, 8);

}

//下发 参数
void Rs485_Main_Send_Parameter(uint8_t addr)
{
	static uint8_t Buffer[25] = {0x00, 0x10, 0x00, MB_SLAVE_NODE_ADDRESS, 0x00, 0x08, 0x10, 0x00, 0x00, 0x00, 
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,0x00, 0x00, 0x00, 
	0x00, 0x00, 0x00, 0x00, 0x00};
	Buffer[0] = addr;
	uint16_t crc_calculate;
	uint16_t data = 0;
	uint8_t i = 0;
	
	for(i=0; i<8; i++)
	{
		data = Get_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_SLAVE_NODE_ADDRESS + i);
		Buffer[8+(i*2)] = (data & 0xFF);
		Buffer[7+(i*2)] = (data >> 8);
	}

	//crc
	crc_calculate = usMBCRC16( Buffer, 23);
	Buffer[23] = (crc_calculate & 0xFF);
	Buffer[24] = (crc_calculate >> 8);
		
	Main_Modbus_Send(Buffer, 25);

}

//下发 4个寄存器
void Rs485_Main_Output_Control(uint8_t addr)
{
	uint16_t crc_calculate;
	uint16_t set_Speed;
	static uint8_t Buffer[17] = {0x00, 0x10, 0x00, MB_SYSTEM_WORKING_MODE, 0x00, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
	
	//降频 
	if(Is_DownConversion_Type_In_Background() &&(Is_Show_DownConversion_Type_In_LED() == FALSE))
	{
		set_Speed = Get_Down_Conversion_Speed_Now();
	}
	else
		set_Speed = *p_OP_ShowNow_Speed;
	
	//	MAIN_MODBUS_ADAPTER_BOARD_ADDR
	Buffer[0] = (addr & 0xFF);
		
	Buffer[8] = (*p_PMode_Now & 0xFF);
	Buffer[7] = (*p_PMode_Now >> 8);
	
	Buffer[10] = (*p_System_State_Machine & 0xFF);
	Buffer[9] = (*p_System_State_Machine >> 8);
		
	Buffer[12] = (set_Speed & 0xFF);
	Buffer[11] = (set_Speed >> 8);
		
	Buffer[14] = (*p_OP_ShowNow_Time & 0xFF);
	Buffer[13] = (*p_OP_ShowNow_Time >> 8);
		
	//crc
	crc_calculate = usMBCRC16( Buffer, 15);
	Buffer[15] = (crc_calculate & 0xFF);
	Buffer[16] = (crc_calculate >> 8);
		
	Main_Modbus_Send(Buffer, 17);
}


// 读 故障位
void Rs485_Main_Read_sysFault(uint8_t addr)
{
	uint16_t crc_calculate;
	uint8_t buffer[8] = {0x00, 0x04, 0x00, MB_SYSTEM_FAULT_STATUS, 0x00, 0x0E, 0x00, 0x00};
	buffer[0] = addr;
	
	if( HAL_UART_Receive_IT(&huart4, (uint8_t *)aRxBuffer4, 1)!= HAL_OK)
	{
	 __HAL_UART_ENABLE_IT(&huart4, UART_IT_ERR);
	}
	
	//crc
	crc_calculate = usMBCRC16( buffer, 6);
	buffer[6] = (crc_calculate & 0xFF);
	buffer[7] = (crc_calculate >> 8);
		
	Main_Modbus_Send(buffer, 8);
}

// 读 故障位 + 中控控制
void Rs485_Main_Read_InputBuffer(uint8_t addr)
{
	uint16_t crc_calculate;
	//uint8_t buffer[8] = {addr, 0x04, 0x00, MB_SYSTEM_FAULT_STATUS, 0x00, 0x1E, 0x00, 0x00};
	uint8_t buffer[8] = {addr, 0x04, 0x00, MB_MACHINE_MODEL_CODE, 0x00, 0x28, 0x00, 0x00};
	
	if( HAL_UART_Receive_IT(&huart4, (uint8_t *)aRxBuffer4, 1)!= HAL_OK)
	{
	 __HAL_UART_ENABLE_IT(&huart4, UART_IT_ERR);
	}
	
	//crc
	crc_calculate = usMBCRC16( buffer, 6);
	buffer[6] = (crc_calculate & 0xFF);
	buffer[7] = (crc_calculate >> 8);
		
	Main_Modbus_Send(buffer, 8);
}

// 读 信息
void Rs485_Main_Read_Info(uint8_t addr)
{
	uint16_t crc_calculate;
	uint8_t buffer[8] = {0x00, 0x04, 0x00, MB_MACHINE_MODEL_CODE, 0x00, 0x0A, 0x00, 0x00};
	buffer[0] = addr;
	
	//crc
	crc_calculate = usMBCRC16( buffer, 6);
	buffer[6] = (crc_calculate & 0xFF);
	buffer[7] = (crc_calculate >> 8);
		
	Main_Modbus_Send(buffer, 8);
}

// 读 版本
void Rs485_Main_Read_Version(uint8_t addr)
{
	uint16_t crc_calculate;
	uint8_t buffer[8] = {addr, 0x04, 0x00, MB_DISPLAY_SOFTWARE_VERSION_HIGH, 0x00, 0x02, 0x00, 0x00};
	
	//crc
	crc_calculate = usMBCRC16( buffer, 6);
	buffer[6] = (crc_calculate & 0xFF);
	buffer[7] = (crc_calculate >> 8);
		
	Main_Modbus_Send(buffer, 8);
}


// 读 中控控制
void Rs485_Main_Read_Ctrl(uint8_t addr)
{
	uint16_t crc_calculate;
	uint8_t buffer[8] = {0x00, 0x04, 0x00, MB_SYSTEM_WORKING_MODE, 0x00, 0x07, 0x00, 0x00};
	buffer[0] = addr;
	
	//crc
	crc_calculate = usMBCRC16( buffer, 6);
	buffer[6] = (crc_calculate & 0xFF);
	buffer[7] = (crc_calculate >> 8);
		
	Main_Modbus_Send(buffer, 8);
}

// 获取 LED状态 
void get_led_shate_buffer(uint8_t* p_buf )
{
	static ModbusLedStateUnion led_state;
	
	memset(&led_state,0,sizeof(ModbusLedStateUnion));
	
	if(System_is_Power_Off() == 0)
	{
		if(System_is_Normal_Operation() && (System_Mode_Surf() == 0))
			led_state.Led_State_Obj.led_KeySpeed = KEY_BOARD_LED_ON;
		else
			led_state.Led_State_Obj.led_KeySpeed = KEY_BOARD_LED_OFF;
		
		if(System_is_Error())
		{
			led_state.Led_State_Obj.led_Speed20 = KEY_BOARD_LED_SLOW_FLASH;
			led_state.Led_State_Obj.led_Speed40 = KEY_BOARD_LED_SLOW_FLASH;
			led_state.Led_State_Obj.led_Speed60 = KEY_BOARD_LED_SLOW_FLASH;
			led_state.Led_State_Obj.led_Speed80 = KEY_BOARD_LED_SLOW_FLASH;
			led_state.Led_State_Obj.led_Speed100 = KEY_BOARD_LED_SLOW_FLASH;
		}
		else
		{
			if(*p_OP_ShowNow_Speed > 80)
				led_state.Led_State_Obj.led_Speed100 = KEY_BOARD_LED_ON;
			if(*p_OP_ShowNow_Speed > 60)
				led_state.Led_State_Obj.led_Speed80 = KEY_BOARD_LED_ON;
			if(*p_OP_ShowNow_Speed > 40)
				led_state.Led_State_Obj.led_Speed60 = KEY_BOARD_LED_ON;
			if(*p_OP_ShowNow_Speed > 20)
				led_state.Led_State_Obj.led_Speed40 = KEY_BOARD_LED_ON;
			if(*p_OP_ShowNow_Speed > 0)
				led_state.Led_State_Obj.led_Speed20 = KEY_BOARD_LED_ON;
		}
	}	
	
	p_buf[0] = led_state.Led_State_Data[3];
	p_buf[1] = led_state.Led_State_Data[2];
	p_buf[2] = led_state.Led_State_Data[1];
	p_buf[3] = led_state.Led_State_Data[0];
	//memcpy(p_buf, &led_state, sizeof(ModbusLedStateUnion));
}


// 读 按键值 (下发LED)
void Rs485_Main_Read_KeyVaule(void)
{
	uint16_t crc_calculate;
	uint8_t buffer[8] = {MAIN_MODBUS_KEY_BOARD_ADDR, 0x03, 0x00, MB_ANALOG_KEY_VALUE, 0x00, 0x01, 0x00, 0x00};
	
	//crc
	crc_calculate = usMBCRC16( buffer, 6);
	buffer[6] = (crc_calculate & 0xFF);
	buffer[7] = (crc_calculate >> 8);
		
	Main_Modbus_Send(buffer, 8);
}
		
// 写 灯状态
void Rs485_Main_Write_LedVaule(void)
{
	uint16_t crc_calculate;
	uint8_t buffer[10] = {MAIN_MODBUS_KEY_BOARD_ADDR, 0x46, 0x05, 0x81, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
	
	get_led_shate_buffer(&buffer[4]);
	
	//crc
	crc_calculate = usMBCRC16( buffer, 8);
	buffer[8] = (crc_calculate & 0xFF);
	buffer[9] = (crc_calculate >> 8);
		
	Main_Modbus_Send(buffer, 10);
}

// 写 控制命令
void Rs485_Main_Write_CmdVaule(uint8_t addr, uint16_t cmd)
{
	uint16_t crc_calculate;
	uint8_t buffer[8] = {0x00, 0x06, 0x00, MB_SYSTEM_SELF_TEST_STATE, 0x00, 0x00, 0x00, 0x00};
	buffer[0] = addr;
	
	buffer[4] = cmd>>8;
	buffer[5] = cmd&0xff;
	
	//crc
	crc_calculate = usMBCRC16( buffer, 6);
	buffer[6] = (crc_calculate & 0xFF);
	buffer[7] = (crc_calculate >> 8);
		
	Main_Modbus_Send(buffer, 8);
}


// 接收数据

uint16_t get_debug_buffer_len(void)
{
	uint16_t buf_len = 0;
	
	if(Debug_Read_Buffer[1] >= 0x80)//错误码
		buf_len = 5;
	else
	{
		if((Debug_Read_Buffer[1] == 0x04)||(Debug_Read_Buffer[1] == 0x06))
		{
			buf_len = Debug_Read_Buffer[2] + 5;
		}
		else if(Debug_Read_Buffer[1] == 0x03)
		{
#ifdef EXTERNAL_EMBED_HOME_SCREEN
			buf_len = 8;
#else
			buf_len = Debug_Read_Buffer[2] + 5;
#endif
		}
		else if(Debug_Read_Buffer[1] == 0x10)
		{
			buf_len = 8;
		}
		else if(Debug_Read_Buffer[1] == 0x46)
		{
			buf_len = 8;
		}
	}
	return buf_len;
}

uint8_t check_debug_buffer_finish(void)
{
	uint8_t res = 0;
	
	if(((Debug_Read_Buffer[0] == MAIN_MODBUS_ADAPTER_BOARD_ADDR) || 
		(Debug_Read_Buffer[0] == MAIN_MODBUS_ADAPTER_02_BOARD_ADDR) ||
		(Debug_Read_Buffer[0] == MAIN_MODBUS_KEY_BOARD_ADDR)) &&(Rs485_Main_Buffer_len > 3))
	{
		if(get_debug_buffer_len() <= Rs485_Main_Buffer_len)
			res = 1;
	}
	
	return res;
}

// 重启
void Rs485_Main_Uart_Restar(void)
{
	if(HAL_UART_DeInit(&huart4) != HAL_OK)
  {
    Error_Handler();
  }
  
  // 重新打开串口
  MX_UART4_Init();
	Metering_Receive_Init();
}

void Rs485_Main_IRQ_CallBack(uint8_t data)
{
	//static uint8_t Ctrl_Data[8] = {0};
	Debug_Read_Buffer[Rs485_Main_Buffer_len] = data;
	
	if(check_debug_buffer_finish() == 0)
	{
		Rs485_Main_Buffer_len ++;
	}
	if((Debug_Read_Buffer[0] != MAIN_MODBUS_ADAPTER_BOARD_ADDR) && 
	   (Debug_Read_Buffer[0] != MAIN_MODBUS_ADAPTER_02_BOARD_ADDR) &&
	   (Debug_Read_Buffer[0] != MAIN_MODBUS_KEY_BOARD_ADDR))
	{
		Rs485_Main_Buffer_len = 0;
	}
}
#ifdef FREEROTS_TASK_REQUEST_MAIN_RS485
void Rs485_Main_Handler(void)
{
	//static uint16_t Fault_Cnt = 0;	
	uint16_t crc_calculate;
	uint16_t buf_len = 0;
	uint16_t temp_data = 0;
	char device_version[16] = {0};
	
	// 指向当前要更新的适配器数据结构
	AdapterBoardData_t *pTargetData = NULL;
	
	// ===================  通讯故障
#ifndef SYSTEM_DEBUG_MODE
	Main_RS485_Timer_cnt ++;
	if(Main_RS485_Timer_cnt > FAULT_RS485_MAIN_LOSS_TIME)
	{
		Set_Motor_Fault_State( E204_MAIN_RS485_LOSS );							//驱动板 通讯故障
		Rs485_Main_Uart_Restar();
		Main_RS485_Timer_cnt = 0;
	}
#endif
	
	if(Rs485_Main_Buffer_static != 0)
		return;
	
	if(check_debug_buffer_finish())
	{
		//通讯故障 恢复
		ReSet_Motor_Fault_State(E204_MAIN_RS485_LOSS);
		#ifdef FREEROTS_TASK_REQUEST_MAIN_RS485
			Main_RS485_Timer_cnt = 0;
		#endif
		Rs485_Main_Buffer_static = 1;
		
		// 根据节点地址选择目标数据结构
		switch(Debug_Read_Buffer[0]) {
			case MAIN_MODBUS_ADAPTER_BOARD_ADDR:
				pTargetData = &AdapterBoardData_01;
				break;
			case MAIN_MODBUS_ADAPTER_02_BOARD_ADDR:
				pTargetData = &AdapterBoardData_02;
				break;
			case MAIN_MODBUS_KEY_BOARD_ADDR:
				// 按键板数据单独处理，不需要适配器数据结构
				break;
			default:
				return;
		}
		
		if(Debug_Read_Buffer[1] == 0x03)
		{
			buf_len = Debug_Read_Buffer[2] + 3;
			crc_calculate = usMBCRC16( Debug_Read_Buffer, buf_len);
				
			if((Debug_Read_Buffer[buf_len] == (crc_calculate & 0xFF)) && (Debug_Read_Buffer[buf_len +1] == (crc_calculate  >> 8)))
			{
				if(Debug_Read_Buffer[2] == 0x10)	//	读参数
				{
					//p_DeviceBoard_Read_Cnt += 1;
					if((Debug_Read_Buffer[4] != 0xFF)&&(Debug_Read_Buffer[4] != 0))
					{
						// 节点地址
						*p_Local_Address = Debug_Read_Buffer[3] << 8 | Debug_Read_Buffer[4];
						MB_Node_Address_Set(*p_Local_Address);
					}
					if((Debug_Read_Buffer[6] <= 3)&&(Debug_Read_Buffer[4] != 0))
					{
						temp_data = Debug_Read_Buffer[5] << 8 | Debug_Read_Buffer[6];
						if(temp_data != *p_Baud_Rate)
						{
							// 当前模式
							*p_Baud_Rate = temp_data;
							//保存
							Write_MbBuffer_Later();
						}
					}
					//===============================================================
				}
				if(Debug_Read_Buffer[2] == 0x04)	// 按键板 版本
				{
					Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  MB_KEYBOARD_SOFTWARE_VERSION_HIGH,  Debug_Read_Buffer[4]);
					Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  MB_KEYBOARD_SOFTWARE_VERSION_LOW,  	Debug_Read_Buffer[5] << 8 | Debug_Read_Buffer[6]);
				
					sprintf(device_version,"%d.%d.%d",Debug_Read_Buffer[4],Debug_Read_Buffer[5],Debug_Read_Buffer[6]);
					STMFLASH_Write(BOOT_FLASH_ADDR_KEY_BOARD_VERSION,(uint16_t*)device_version,FLASH_ADDR_OFFSET_KEY_BOARD_VERSION/2);
				}
			}
		}
		else if(Debug_Read_Buffer[1] == 0x04)
		{
			buf_len = Debug_Read_Buffer[2] + 3;
			crc_calculate = usMBCRC16( Debug_Read_Buffer, buf_len);
				
			if((Debug_Read_Buffer[buf_len] == (crc_calculate & 0xFF)) && (Debug_Read_Buffer[buf_len +1] == (crc_calculate  >> 8)) && (buf_len > 3))
			{
				if(Debug_Read_Buffer[2] == 0x14)	// 信息
				{
					if(Debug_Read_Buffer[0] == MAIN_MODBUS_ADAPTER_BOARD_ADDR)	// 板 1
					{
						Main_Control_Board_Offline_01 = 0;
						System_Model_Code_01 = Debug_Read_Buffer[3] << 8 | Debug_Read_Buffer[4];
						Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  MB_MACHINE_MODEL_CODE,  	System_Model_Code_01);
						Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  MB_MODBUS_RS485_VERSION,  Debug_Read_Buffer[5] << 8 | Debug_Read_Buffer[6]);
					
						sprintf(device_version,"%d.%d.%d",Debug_Read_Buffer[8],Debug_Read_Buffer[9],Debug_Read_Buffer[10]);
						STMFLASH_Write(BOOT_FLASH_ADDR_DRIVE_CONTROL_01_VERSION,(uint16_t*)device_version,FLASH_ADDR_OFFSET_DRIVE_CONTROL_01_VERSION/2);
						
						Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  MB_DRIVER_SOFTWARE_VERSION_HIGH,  Debug_Read_Buffer[8]);
						Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  MB_DRIVER_SOFTWARE_VERSION_LOW,  	Debug_Read_Buffer[9] << 8 | Debug_Read_Buffer[10]);
					
						Embed_System_Drive_Version_01 = (Debug_Read_Buffer[15] << 24) | (Debug_Read_Buffer[16] << 16) | (Debug_Read_Buffer[17] << 8) | Debug_Read_Buffer[18];

					}
					else if(Debug_Read_Buffer[0] == MAIN_MODBUS_ADAPTER_02_BOARD_ADDR)	// 板 2
					{
						Main_Control_Board_Offline_02 = 0;
						System_Model_Code_02 = Debug_Read_Buffer[3] << 8 | Debug_Read_Buffer[4];
						
						sprintf(device_version,"%d.%d.%d",Debug_Read_Buffer[8],Debug_Read_Buffer[9],Debug_Read_Buffer[10]);
						STMFLASH_Write(BOOT_FLASH_ADDR_DRIVE_CONTROL_02_VERSION,(uint16_t*)device_version,FLASH_ADDR_OFFSET_DRIVE_CONTROL_02_VERSION/2);
						
						Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  MB_DRIVER_HARDWARE_VERSION_HIGH,  Debug_Read_Buffer[8]);
						Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  MB_DRIVER_HARDWARE_VERSION_LOW,  	Debug_Read_Buffer[9] << 8 | Debug_Read_Buffer[10]);
						
						Embed_System_Drive_Version_02 = (Debug_Read_Buffer[15] << 24) | (Debug_Read_Buffer[16] << 16) | (Debug_Read_Buffer[17] << 8) | Debug_Read_Buffer[18];

					}
				}
				else if(Debug_Read_Buffer[2] == 0x04)	// 版本
				{
					if(Debug_Read_Buffer[0] == MAIN_MODBUS_ADAPTER_02_BOARD_ADDR)	// 板2
					{
						sprintf(device_version,"%d.%d.%d",Debug_Read_Buffer[4],Debug_Read_Buffer[5],Debug_Read_Buffer[6]);
						STMFLASH_Write(BOOT_FLASH_ADDR_DRIVE_CONTROL_02_VERSION,(uint16_t*)device_version,FLASH_ADDR_OFFSET_DRIVE_CONTROL_02_VERSION/2);
						
						Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  MB_DRIVER_HARDWARE_VERSION_HIGH,  Debug_Read_Buffer[4]);
						Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  MB_DRIVER_HARDWARE_VERSION_LOW,  	Debug_Read_Buffer[5] << 8 | Debug_Read_Buffer[6]);
					}
					else if(Debug_Read_Buffer[0] == MAIN_MODBUS_ADAPTER_BOARD_ADDR)	// 板 1
					{
						sprintf(device_version,"%d.%d.%d",Debug_Read_Buffer[4],Debug_Read_Buffer[5],Debug_Read_Buffer[6]);
						STMFLASH_Write(BOOT_FLASH_ADDR_DRIVE_CONTROL_01_VERSION,(uint16_t*)device_version,FLASH_ADDR_OFFSET_DRIVE_CONTROL_01_VERSION/2);
					
						Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  MB_DRIVER_SOFTWARE_VERSION_HIGH,  Debug_Read_Buffer[4]);
						Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  MB_DRIVER_SOFTWARE_VERSION_LOW,  	Debug_Read_Buffer[5] << 8 | Debug_Read_Buffer[6]);
					}
					SysSoftReset();// 软件复位
				}
				else if(Debug_Read_Buffer[2] == 0x1C)	//	故障
				{
					// 存储到适配器数据结构
					if(pTargetData != NULL) {
						//	系统故障状态
						temp_data = Debug_Read_Buffer[3] << 8 | Debug_Read_Buffer[4];
						pTargetData->System_Fault_Static = temp_data;
						
						//电机 故障状态
						pTargetData->Motor_Fault_Static = Debug_Read_Buffer[5] << 8 | Debug_Read_Buffer[6];
						//mos 温度
						pTargetData->Mos_Temperature = Debug_Read_Buffer[7] << 8 | Debug_Read_Buffer[8];
						//电箱 温度
						pTargetData->Box_Temperature = Debug_Read_Buffer[9] << 8 | Debug_Read_Buffer[10];
						//母线 电压
						pTargetData->Motor_Bus_Voltage = Debug_Read_Buffer[11] << 8 | Debug_Read_Buffer[12];
						//母线 电流
						pTargetData->Motor_Bus_Current = Debug_Read_Buffer[13] << 8 | Debug_Read_Buffer[14];
									
						//电机 电流
						pTargetData->Motor_Current = Debug_Read_Buffer[17] << 24 | Debug_Read_Buffer[18] << 16 | Debug_Read_Buffer[15] << 8 | Debug_Read_Buffer[16];
						//电机 实际 转速
						pTargetData->Motor_Reality_Speed = Debug_Read_Buffer[21] << 24 | Debug_Read_Buffer[22] << 16 | Debug_Read_Buffer[19] << 8 | Debug_Read_Buffer[20];
						//电机 下发 实际 转速
						pTargetData->Send_Reality_Speed = Debug_Read_Buffer[25] << 24 | Debug_Read_Buffer[26] << 16 | Debug_Read_Buffer[23] << 8 | Debug_Read_Buffer[24];
						
						//电机 实际 功率
						pTargetData->Motor_Reality_Power = Debug_Read_Buffer[29] << 24 | Debug_Read_Buffer[30] << 16 | Debug_Read_Buffer[27] << 8 | Debug_Read_Buffer[28];
					}

					// 汇总数据到原寄存器
					Merge_Adapter_Data();
					
					// 高温 		降频	mos
					Check_Down_Conversion_MOS_Temperature((*p_Mos_Temperature)/10);
					// 输出电流 	降频
					Check_Down_Conversion_Motor_Current(*p_Motor_Current/100);
					// 温度 	降频
					Check_Down_Conversion_BOX_Temperature((*p_Box_Temperature)/10);
				}
				else if(Debug_Read_Buffer[2] == 0x0E)	//	中控控制
				{
					// 存储到适配器数据结构
					if(pTargetData != NULL) {
						if(Debug_Read_Buffer[3] != 0xFF)
						{
							// 当前模式
							pTargetData->PMode_Now = Debug_Read_Buffer[3] << 8 | Debug_Read_Buffer[4];
							System_Para_Set_PMode(pTargetData->PMode_Now, CTRL_FROM_RS485);
						}
						if(Debug_Read_Buffer[5] != 0xFF)//	状态机
						{
							// 状态机
							pTargetData->System_State_Machine = Debug_Read_Buffer[5] << 8 | Debug_Read_Buffer[6];
							System_Para_Set_Status(pTargetData->System_State_Machine, CTRL_FROM_RS485);
						}
						if(Debug_Read_Buffer[7] != 0xFF)
						{
							// 当前速度
							pTargetData->OP_ShowNow_Speed = Debug_Read_Buffer[7] << 8 | Debug_Read_Buffer[8];
							System_Para_Set_Speed(pTargetData->OP_ShowNow_Speed, CTRL_FROM_RS485);
						}
					}
					
					// 汇总数据到原寄存器
					Merge_Adapter_Data();
					if(Debug_Read_Buffer[9] != 0xFF)
					{
						// 当前时间
						*p_OP_ShowNow_Time = Debug_Read_Buffer[9] << 8 | Debug_Read_Buffer[10];
						System_Para_Set_Time(*p_OP_ShowNow_Time, CTRL_FROM_RS485);
					}
					if((Debug_Read_Buffer[12] != 0xFF)&&(Debug_Read_Buffer[12] != 0))
					{
						// 节点地址
						*p_Local_Address = Debug_Read_Buffer[11] << 8 | Debug_Read_Buffer[12];
						MB_Node_Address_Set(*p_Local_Address);		
					}
					if((Debug_Read_Buffer[14] <= 3)&&(Debug_Read_Buffer[12] != 0))
					{
						temp_data = Debug_Read_Buffer[13] << 8 | Debug_Read_Buffer[14];
						if(temp_data != *p_Baud_Rate)
						{
							// 波特率
							*p_Baud_Rate = temp_data;
							//保存
							Write_MbBuffer_Later();
						}
					}
					if((Debug_Read_Buffer[16] > 0)&&(Debug_Read_Buffer[16] != 0xFF)&&(Debug_Read_Buffer[15] < 8))
					{
					  temp_data = Debug_Read_Buffer[15] << 8 | Debug_Read_Buffer[16];
						Set_DataAddr_Value( MB_FUNC_READ_HOLDING_REGISTER,  MB_ANALOG_KEY_VALUE,  	temp_data);
					}
				}
				else if(Debug_Read_Buffer[2] == 0x50)	//	故障 + 中控控制
				{
					*p_DeviceBoard_Read_Cnt += 1;
					
					if(Debug_Read_Buffer[0] == MAIN_MODBUS_ADAPTER_BOARD_ADDR)	// 板 1
					{
						Main_Control_Board_Offline_01 = 0;
						System_Model_Code_01 = Debug_Read_Buffer[3] << 8 | Debug_Read_Buffer[4];
						Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  MB_MACHINE_MODEL_CODE,  	System_Model_Code_01);
						Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  MB_MODBUS_RS485_VERSION,  Debug_Read_Buffer[5] << 8 | Debug_Read_Buffer[6]);
					
						sprintf(device_version,"%d.%d.%d",Debug_Read_Buffer[8],Debug_Read_Buffer[9],Debug_Read_Buffer[10]);
						STMFLASH_Write(BOOT_FLASH_ADDR_DRIVE_CONTROL_01_VERSION,(uint16_t*)device_version,FLASH_ADDR_OFFSET_DRIVE_CONTROL_01_VERSION/2);
						
						Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  MB_DRIVER_SOFTWARE_VERSION_HIGH,  Debug_Read_Buffer[8]);
						Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  MB_DRIVER_SOFTWARE_VERSION_LOW,  	Debug_Read_Buffer[9] << 8 | Debug_Read_Buffer[10]);
					
						Embed_System_Drive_Version_01 = (Debug_Read_Buffer[15] << 24) | (Debug_Read_Buffer[16] << 16) | (Debug_Read_Buffer[17] << 8) | Debug_Read_Buffer[18];

					}
					else if(Debug_Read_Buffer[0] == MAIN_MODBUS_ADAPTER_02_BOARD_ADDR)	// 板 2
					{
						Main_Control_Board_Offline_02 = 0;
						System_Model_Code_02 = Debug_Read_Buffer[3] << 8 | Debug_Read_Buffer[4];
						
						sprintf(device_version,"%d.%d.%d",Debug_Read_Buffer[8],Debug_Read_Buffer[9],Debug_Read_Buffer[10]);
						STMFLASH_Write(BOOT_FLASH_ADDR_DRIVE_CONTROL_02_VERSION,(uint16_t*)device_version,FLASH_ADDR_OFFSET_DRIVE_CONTROL_02_VERSION/2);
						
						Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  MB_DRIVER_HARDWARE_VERSION_HIGH,  Debug_Read_Buffer[8]);
						Set_DataAddr_Value( MB_FUNC_READ_INPUT_REGISTER,  MB_DRIVER_HARDWARE_VERSION_LOW,  	Debug_Read_Buffer[9] << 8 | Debug_Read_Buffer[10]);
						
						Embed_System_Drive_Version_02 = (Debug_Read_Buffer[15] << 24) | (Debug_Read_Buffer[16] << 16) | (Debug_Read_Buffer[17] << 8) | Debug_Read_Buffer[18];

					}
					// 存储到适配器数据结构
					if(pTargetData != NULL) {
						//	系统故障状态
						temp_data = Debug_Read_Buffer[23] << 8 | Debug_Read_Buffer[24];
						pTargetData->System_Fault_Static = temp_data;
						//电机 故障状态
						pTargetData->Motor_Fault_Static = Debug_Read_Buffer[25] << 8 | Debug_Read_Buffer[26];
						//mos 温度
						pTargetData->Mos_Temperature = Debug_Read_Buffer[27] << 8 | Debug_Read_Buffer[28];
						//电箱 温度
						pTargetData->Box_Temperature = Debug_Read_Buffer[29] << 8 | Debug_Read_Buffer[30];
						//母线 电压
						pTargetData->Motor_Bus_Voltage = Debug_Read_Buffer[31] << 8 | Debug_Read_Buffer[32];
						//母线 电流
						pTargetData->Motor_Bus_Current = Debug_Read_Buffer[33] << 8 | Debug_Read_Buffer[34];
									
						//电机 电流
						pTargetData->Motor_Current = Debug_Read_Buffer[37] << 24 | Debug_Read_Buffer[38] << 16 | Debug_Read_Buffer[35] << 8 | Debug_Read_Buffer[36];
						//电机 实际 转速
						pTargetData->Motor_Reality_Speed = Debug_Read_Buffer[41] << 24 | Debug_Read_Buffer[42] << 16 | Debug_Read_Buffer[39] << 8 | Debug_Read_Buffer[40];
						//电机 下发 实际 转速
						pTargetData->Send_Reality_Speed = Debug_Read_Buffer[45] << 24 | Debug_Read_Buffer[46] << 16 | Debug_Read_Buffer[43] << 8 | Debug_Read_Buffer[44];
						
						//电机 实际 功率
						pTargetData->Motor_Reality_Power = Debug_Read_Buffer[49] << 24 | Debug_Read_Buffer[50] << 16 | Debug_Read_Buffer[47] << 8 | Debug_Read_Buffer[48];
					}
					
					// 10KNTC温度1 2 3
					*p_Mos_ntc_tmp[0] = Debug_Read_Buffer[51]<<8 | Debug_Read_Buffer[52];
					*p_Mos_ntc_tmp[1] = Debug_Read_Buffer[53]<<8 | Debug_Read_Buffer[54];
					*p_Mos_ntc_tmp[2] = Debug_Read_Buffer[55]<<8 | Debug_Read_Buffer[56];
					
					// 汇总数据到原寄存器
					Merge_Adapter_Data();
					
					// 高温 		降频	mos
					Check_Down_Conversion_MOS_Temperature((*p_Mos_Temperature)/10);
					// 输出电流 	降频
					Check_Down_Conversion_Motor_Current(*p_Motor_Current/100);
					// 温度 	降频
					Check_Down_Conversion_BOX_Temperature((*p_Box_Temperature)/10);
					
					// 存储控制信息到适配器数据结构
					if(pTargetData != NULL) {
						if(Debug_Read_Buffer[3+66] != 0xFF)
						{
							// 当前模式
							pTargetData->PMode_Now = Debug_Read_Buffer[3+66] << 8 | Debug_Read_Buffer[4+66];
							System_Para_Set_PMode(pTargetData->PMode_Now, CTRL_FROM_RS485);
						}
						if(Debug_Read_Buffer[5+66] != 0xFF)//	状态机
						{
							// 状态机
							pTargetData->System_State_Machine = Debug_Read_Buffer[5+66] << 8 | Debug_Read_Buffer[6+66];
							System_Para_Set_Status(pTargetData->System_State_Machine, CTRL_FROM_RS485);
						}
						if(Debug_Read_Buffer[7+66] != 0xFF)
						{
							// 当前速度
							pTargetData->OP_ShowNow_Speed = Debug_Read_Buffer[7+66] << 8 | Debug_Read_Buffer[8+66];
							System_Para_Set_Speed(pTargetData->OP_ShowNow_Speed, CTRL_FROM_RS485);
						}
					}
					
					if(Debug_Read_Buffer[9+66] != 0xFF)
					{
						// 当前时间
						*p_OP_ShowNow_Time = Debug_Read_Buffer[9+66] << 8 | Debug_Read_Buffer[10+66];
						System_Para_Set_Time(*p_OP_ShowNow_Time, CTRL_FROM_RS485);
					}
					if((Debug_Read_Buffer[12+66] != 0xFF)&&(Debug_Read_Buffer[12+66] != 0))
					{
						// 节点地址
						*p_Local_Address = Debug_Read_Buffer[11+66] << 8 | Debug_Read_Buffer[12+66];
						MB_Node_Address_Set(*p_Local_Address);		
					}
					if((Debug_Read_Buffer[14+66] <= 3)&&(Debug_Read_Buffer[12+66] != 0))
					{
						temp_data = Debug_Read_Buffer[13+66] << 8 | Debug_Read_Buffer[14+66];
						if(temp_data != *p_Baud_Rate)
						{
							// 波特率
							*p_Baud_Rate = temp_data;
							//保存
							Write_MbBuffer_Later();
						}
					}
					if((Debug_Read_Buffer[16+66] > 0)&&(Debug_Read_Buffer[16+66] != 0xFF)&&(Debug_Read_Buffer[15+66] < 8))
					{
					  temp_data = Debug_Read_Buffer[15+66] << 8 | Debug_Read_Buffer[16+66];
						Set_DataAddr_Value( MB_FUNC_READ_HOLDING_REGISTER,  MB_ANALOG_KEY_VALUE,  	temp_data);
					}
					
					// 重新汇总数据（控制信息可能已更新）
					Merge_Adapter_Data();
				}
			}
		}
		else if(Debug_Read_Buffer[1] == 0x46)
		{
			*p_KeyBoard_Read_Cnt += 1;
			buf_len = Debug_Read_Buffer[2] + 3;
			crc_calculate = usMBCRC16( Debug_Read_Buffer, buf_len);
				
			if((Debug_Read_Buffer[buf_len] == (crc_calculate & 0xFF)) && (Debug_Read_Buffer[buf_len +1] == (crc_calculate  >> 8)))
			{
				if(Debug_Read_Buffer[3] == 0x01)	// 按键 型号 01
				{
					if((Debug_Read_Buffer[4] == 1) && (Debug_Read_Buffer[5] == 1))//开关
					{
						Set_DataAddr_Value( MB_FUNC_READ_HOLDING_REGISTER,  MB_ANALOG_KEY_VALUE,  	0x0010);
					}
					else if((Debug_Read_Buffer[4] == 2) && (Debug_Read_Buffer[5] == 1))//调速
					{
						if(System_is_Normal_Operation() && (System_Mode_Surf() == 0))
						{
							Set_DataAddr_Value( MB_FUNC_READ_HOLDING_REGISTER,  MB_ANALOG_KEY_VALUE,  	0x0020);
						}
					}
				}
				else 
				{
				}
			}
		}
		Rs485_Main_Buffer_len = 0;
		Rs485_Main_Buffer_static = 0;
	}
}
#endif

// 发送间隔：每200ms发送一次（20ms * 10）
#define RS485_MAIN_SEND_INTERVAL				(10)
// case 0 和 case 4 的发送频率：每1s发送一次（200ms * 5），可根据需要改为其他值，如3s则改为15
#define CASE0_CASE4_SEND_INTERVAL				(5)
// case 1 和 case 3 的重发次数
#define CASE1_CASE3_RETRY_COUNT					(1)
// case 1 和 case 3 的强制发送间隔：每2s发送一次（200ms * 10），确保从机状态与主机同步
#define CASE1_CASE3_FORCE_SEND_INTERVAL			(10)

void Rs485_Main_Tasker(void)
{
	static uint8_t Send_Interval_Cnt = 0;	// 发送间隔计数器（每200ms发送一次）
	static uint8_t Case0_Case4_Cnt = 0;		// case 0 和 case 4 的发送频率计数器
	static uint8_t Case1_ReTry_Cnt = 0;		// case 1 的重发计数器
	static uint8_t Case3_ReTry_Cnt = 0;		// case 3 的重发计数器
	static uint8_t Case0_Case4_Select = 0;	// case 0 和 case 4 的选择标志
	static uint8_t Case1_Force_Send_Cnt = 0;	// case 1 的强制发送计数器（每2s发送一次）
	static uint8_t Case3_Force_Send_Cnt = 0;	// case 3 的强制发送计数器（每2s发送一次）
	
	static uint16_t Send_Mode=0xFFFF;
	static uint16_t Send_State=0xFFFF;
	static uint16_t Send_Speed=0xFFFF;
	static uint8_t Send_Time=0;
	
	static uint16_t Send_Mode_02=0xFFFF;
	static uint16_t Send_State_02=0xFFFF;
	static uint16_t Send_Speed_02=0xFFFF;
	static uint8_t Send_Time_02=0;
		
	if(System_is_OTA())
		return;
	
	// 每200ms发送一次数据
	Send_Interval_Cnt++;
	if(Send_Interval_Cnt >= RS485_MAIN_SEND_INTERVAL)
	{
		Send_Interval_Cnt = 0;
		
#if IS_EMBED_SYSTEM_TYPE(SYSTEM_PRODUCT_PROJECT_NAME)
		if(MainModbus_Send_Cmd != 0)
		{
			if(MainModbus_Send_Cmd == 0xAE57)//出厂设置
			{
				Rs485_Main_Write_CmdVaule(MAIN_MODBUS_ADAPTER_BOARD_ADDR, 0xAE57);
				Rs485_Main_Write_CmdVaule(MAIN_MODBUS_ADAPTER_02_BOARD_ADDR, 0xAE57);
			}
			
			MainModbus_Send_Cmd = 0;
			return;
		}
#endif
		
		// 优先级：case 1 > case 3 > case 0 > case 4 > case 2
		// 每200ms只发送一包数据，高优先级优先
		// case 1：发送控制到适配器1（优先级最高）
		if((Send_Mode != *p_PMode_Now) || (Send_State != *p_System_State_Machine) || (Send_Speed != *p_OP_ShowNow_Speed) 
				|| ((Send_Time++ > 5) && Is_DownConversion_Type_In_Background() &&(Is_Show_DownConversion_Type_In_LED() == FALSE)) 
				|| (Case1_ReTry_Cnt > 0) || (Case1_Force_Send_Cnt >= CASE1_CASE3_FORCE_SEND_INTERVAL))
		{
			if((Send_Mode != *p_PMode_Now) || (Send_State != *p_System_State_Machine) || (Send_Speed != *p_OP_ShowNow_Speed))
				Case1_ReTry_Cnt = CASE1_CASE3_RETRY_COUNT;
			
			Rs485_Main_Output_Control(MAIN_MODBUS_ADAPTER_BOARD_ADDR);
			//////////////////////降频 /////////////////////////////////////////////////////////////////////////////////
			/*(Is_DownConversion_Type_In_Background() &&(Is_Show_DownConversion_Type_In_LED() == FALSE))
				Send_Speed = Get_Down_Conversion_Speed_Now();
			else*/
				Send_Speed = *p_OP_ShowNow_Speed;
			////////////////////////////////////////////////////////////////////////////////////////////////////////////
			Send_Mode = *p_PMode_Now;
			Send_State = *p_System_State_Machine;
			Send_Time = 0;
			Case1_Force_Send_Cnt = 0;	// 重置强制发送计数器
			
			if(Case1_ReTry_Cnt > 0)
				Case1_ReTry_Cnt--;
			
			return;
		}
		
		// case 3：发送控制到适配器2（优先级次高）
		if((Send_Mode_02 != *p_PMode_Now) || (Send_State_02 != *p_System_State_Machine) || (Send_Speed_02 != *p_OP_ShowNow_Speed) 
				|| ((Send_Time_02++ > 5) && Is_DownConversion_Type_In_Background() &&(Is_Show_DownConversion_Type_In_LED() == FALSE)) 
				|| (Case3_ReTry_Cnt > 0) || (Case3_Force_Send_Cnt >= CASE1_CASE3_FORCE_SEND_INTERVAL))
		{
			if((Send_Mode_02 != *p_PMode_Now) || (Send_State_02 != *p_System_State_Machine) || (Send_Speed_02 != *p_OP_ShowNow_Speed))
				Case3_ReTry_Cnt = CASE1_CASE3_RETRY_COUNT;
				
			Rs485_Main_Output_Control(MAIN_MODBUS_ADAPTER_02_BOARD_ADDR);
			Send_Mode_02 = *p_PMode_Now;
			Send_State_02 = *p_System_State_Machine;
			//////////////////////降频 /////////////////////////////////////////////////////////////////////////////////
			/*if(Is_DownConversion_Type_In_Background() &&(Is_Show_DownConversion_Type_In_LED() == FALSE))
				Send_Speed_02 = Get_Down_Conversion_Speed_Now();
			else*/
				Send_Speed_02 = *p_OP_ShowNow_Speed;
			////////////////////////////////////////////////////////////////////////////////////////////////////////////
			Send_Time_02 = 0;
			Case3_Force_Send_Cnt = 0;	// 重置强制发送计数器
			
			if(Case3_ReTry_Cnt > 0)
				Case3_ReTry_Cnt--;
			
			return;
		}
		
		// case 0 和 case 4：读故障位（按频率发送，每200ms只发一个）
		Case0_Case4_Cnt++;
		if(Case0_Case4_Cnt >= CASE0_CASE4_SEND_INTERVAL)
		{
			Case0_Case4_Cnt = 0;
			
			if(Case0_Case4_Select == 0)
			{
				// case 0：读适配器1故障位（优先级第三）
				Rs485_Main_Read_InputBuffer(MAIN_MODBUS_ADAPTER_BOARD_ADDR);
				if(Main_Control_Board_Offline_01 < 10)
				{
					Main_Control_Board_Offline_01 ++;
					if(Main_Control_Board_Offline_01 == 10)
					{
						Rs485_Main_Read_InputBuffer_Clean(1);
					}
				}
				*p_DeviceBoard_Send_Cnt += 1;
				Case0_Case4_Select = 1;
			}
			else
			{
				// case 4：读适配器2故障位（优先级第四）
				Rs485_Main_Read_InputBuffer(MAIN_MODBUS_ADAPTER_02_BOARD_ADDR);
				if(Main_Control_Board_Offline_02 < 10)
				{
					Main_Control_Board_Offline_02 ++;
					if(Main_Control_Board_Offline_02 == 10)
					{
						Rs485_Main_Read_InputBuffer_Clean(2);
					}
				}
				Case0_Case4_Select = 0;
			}
			return;
		}
		
		// case 2：按键板（优先级最低）
		Rs485_Main_Write_LedVaule();
		*p_KeyBoard_Send_Cnt += 1;
		
		// 递增强制发送计数器（每200ms递增一次）
		Case1_Force_Send_Cnt++;
		Case3_Force_Send_Cnt++;
	}
}

/*
//发送按键 
void Rs485_Main_Send_ButtonOn(uint8_t time, uint8_t key)
{
	uint16_t crc_calculate;
	static uint8_t Buffer[8] = {0x15, 0x06, 0x00, 0x40, 0x00, 0x00, 0x00, 0x00};
	
	Buffer[4] = time;
	Buffer[5] = key;
		
	//crc
	crc_calculate = usMBCRC16( Buffer, 6);
	Buffer[6] = (crc_calculate & 0xFF);
	Buffer[7] = (crc_calculate >> 8);
		
	Main_Modbus_Send(Buffer, 8);

}

//读显示内容
void Rs485_Main_Read_Display(void)
{
	uint16_t crc_calculate;
	uint8_t buffer[8] = {0x15, 0x04, 0x00, 0x40, 0x00, 0x05, 0x32, 0xC9};
	
	//crc
	//crc_calculate = usMBCRC16( Buffer, 15);
	//Buffer[15] = (crc_calculate & 0xFF);
	//Buffer[16] = (crc_calculate >> 8);
		
	Main_Modbus_Send(buffer, 8);

}

*/

//
void Rs485_Main_Send_OTA_Size(uint8_t addr, uint16_t size)
{
	uint16_t crc_calculate;
	
	Debug_Send_Buffer[0] = addr;
	Debug_Send_Buffer[1] = 0x06;
	Debug_Send_Buffer[2] = 0;
	Debug_Send_Buffer[3] = 0x74;
	
	Debug_Send_Buffer[4] = size>>8;
	Debug_Send_Buffer[5] = size;
	
	//crc
	crc_calculate = usMBCRC16( Debug_Send_Buffer, 6);
	Debug_Send_Buffer[6] = (crc_calculate & 0xFF);
	Debug_Send_Buffer[7] = (crc_calculate >> 8);
		
	Main_Modbus_Send(Debug_Send_Buffer, 8);
	Rs485_Main_OTA_Pack_Number = 0;
	osDelay(500);
	Main_Modbus_Send(Debug_Send_Buffer, 8);
	osDelay(500);
	Main_Modbus_Send(Debug_Send_Buffer, 8);
	osDelay(500);
}

//发送数据
void Rs485_Main_Send_OTA_File(uint8_t addr, uint8_t* buf, uint16_t len)
{
	uint16_t crc_calculate;
	
	memset(Debug_Send_Buffer, 0, sizeof(Debug_Send_Buffer));
	
	Debug_Send_Buffer[0] = addr;
	Debug_Send_Buffer[1] = MODBUS_OTA_CMD_CODE;
	Debug_Send_Buffer[2] = 0;
	Debug_Send_Buffer[3] = 0;
	
	if(len == 0)//结束帧
	{
		Debug_Send_Buffer[4] = 0xFF;
		Debug_Send_Buffer[5] = 0xFF;
	}
	else
	{
		Debug_Send_Buffer[4] = Rs485_Main_OTA_Pack_Number>>8;
		Debug_Send_Buffer[5] = Rs485_Main_OTA_Pack_Number;
	}
		
	Debug_Send_Buffer[6] = len>>8;
	Debug_Send_Buffer[7] = len;
	
	memcpy( &Debug_Send_Buffer[8], buf, len);
		
	//crc
	crc_calculate = usMBCRC16( Debug_Send_Buffer, len + 8);
	Debug_Send_Buffer[len + 8] = (crc_calculate & 0xFF);
	Debug_Send_Buffer[len + 9] = (crc_calculate >> 8);
		
	Main_Modbus_Send(Debug_Send_Buffer, len+10);
	Rs485_Main_OTA_Pack_Number ++;
	osDelay(400);
}

#ifdef FREEROTS_TASK_REQUEST_MAIN_RS485
extern TaskHandle_t Rs485Main_TaskHandle;
#endif

void Freertos_TaskSuspend_Rs485_Main(void)
{
#ifdef FREEROTS_TASK_REQUEST_MAIN_RS485
	osThreadSuspend(Rs485Main_TaskHandle);
#endif
}

void Freertos_TaskResume_Rs485_Main(void)
{
#ifdef FREEROTS_TASK_REQUEST_MAIN_RS485
	osThreadResume(Rs485Main_TaskHandle);
#endif
}


void Main_RS485_Read_Timer_Clean(void)
{
#ifdef FREEROTS_TASK_REQUEST_MAIN_RS485
	Main_RS485_Timer_cnt = 0;
#endif
}



