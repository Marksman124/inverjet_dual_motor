
#ifndef _MODBUSSLAVE_H
#define _MODBUSSLAVE_H

#include "stdint.h"

#define MODBUS_OTA_CMD_CODE  		0x41

#define MODBUS_KEYBOARD_CMD_CODE  		0x46

#define MODBUS_SLAVE_TX_RX_MAX_LEN  1200

typedef struct
{
	unsigned char txBuff[MODBUS_SLAVE_TX_RX_MAX_LEN];
	unsigned char rxBuff[MODBUS_SLAVE_TX_RX_MAX_LEN];
	unsigned short rxTimerCnt;
	unsigned char sendCount;
	unsigned char rxTimerEnable;
	unsigned short rxRecvLen;
	unsigned short rxWriteIdx;
	unsigned char rxWriteLock;
	unsigned char slaveId;
	unsigned short timeout;
	unsigned char *reg01Ptr;
	unsigned char *reg02Ptr;
	unsigned short * reg03Ptr;
	unsigned short * reg04Ptr;
	unsigned short * reg05Ptr;
	unsigned short * reg06Ptr;
	unsigned short * reg10Ptr;
	unsigned char* reg0FPtr;
	unsigned short reg01Num;
	unsigned short reg02Num;
	unsigned short reg03Num;
	unsigned short reg04Num;
	unsigned short reg05Num;
	unsigned short reg06Num;
	unsigned short reg10Num;
	unsigned short reg0FNum;
	void (*SerialWrite)(unsigned char *buff,int length);
}ModbusSlaveObj_t;


// led 灯 结构体
typedef struct
{
	uint32_t	led_KeySpeed : 2;
	uint32_t	led_Speed20 : 2;
	uint32_t	led_Speed40 : 2;
	uint32_t	led_Speed60 : 2;
	uint32_t	led_Speed80 : 2;
	uint32_t	led_Speed100 : 2;
	uint32_t	reserve : 20;
}ModbusLedStateObj_t;

//
typedef union {
    ModbusLedStateObj_t Led_State_Obj;
    uint8_t Led_State_Data[4];
} ModbusLedStateUnion;

// led 灯状态值
typedef enum
{
	KEY_BOARD_LED_OFF = 0,				//	熄灭
	KEY_BOARD_LED_ON,							//	常亮
	KEY_BOARD_LED_SLOW_FLASH,			//	慢 闪
	KEY_BOARD_LED_FAST_FLASH,			//	快 闪
} Key_Board_Led_State_Type_enum;

void Chenk_BT_State(unsigned char* p_buffer, unsigned char len);

//主循环运行
void MsProcess(ModbusSlaveObj_t * pObj);
//对象初始化
void MsInit(ModbusSlaveObj_t *pObj,unsigned char slaveId,unsigned short timeout,void (*SerialWrite)(unsigned char *buff,int length));
//串口读取
void MsSerialRead(ModbusSlaveObj_t * pObj,unsigned char *buff,int length);
//超时判断
void MsTimeout(ModbusSlaveObj_t * pObj);
//设置寄存器
void MsConfigureRegister(ModbusSlaveObj_t *pObj,unsigned char cmd,void *reg,unsigned short count);
//错误码定义
typedef enum
{
	MS_OK                          = 0x00,
	MS_Illegal_function 	    = 0x01,
	MS_Illegal_data_address = 0x02,
	MS_Illegal_data_value 	= 0x03,
	MS_Slave_device_failure = 0x04,
	MS_Slave_device_busy 	= 0x06,
	MS_CRC_check_failure 	= 0x0C,
}MsState;

#endif
