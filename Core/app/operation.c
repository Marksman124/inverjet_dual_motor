/**
******************************************************************************
* @file				operation.c
* @brief			操作模块 用于隐藏操作 单独出来便于屏蔽\删除
*
* @author			WQG
* @versions		v1.0
* @date				2024-6-13
******************************************************************************
*/

/* Includes ------------------------------------------------------------------*/
#include "operation.h"
#include "tm1621.h"
#include "key.h"
#include "stdio.h"
#include "wifi.h"					// wifi 模组
#include "debug_protocol.h"	///////////////////////	串口调试
/* Private includes ----------------------------------------------------------*/



/* Private function prototypes -----------------------------------------------*/

//------------------- 按键回调 ----------------------------
//--------------- 短按 -----------------------
// ① 上
void on_Button_1_clicked(void);
// ② 下
void on_Button_2_clicked(void);
// ③ 确认
void on_Button_3_clicked(void);
// ④ 取消
void on_Button_4_Short_Press(void);
void on_Button_1_2_Short_Press(void);
// ① + ③  组合键  短按   切换档位 80级 or 5级
void on_Button_1_3_Short_Press(void);
// ② + ③  组合键  短按
void on_Button_2_3_Short_Press(void);
// ② + ④  组合键  短按
void on_Button_2_4_Short_Press(void);
//--------------- 长按 -----------------------
// 长按
void on_Button_1_Long_Press(void);
void on_Button_2_Long_Press(void);
void on_Button_3_Long_Press(void);
void on_Button_4_Long_Press(void);
void on_Button_1_2_Long_Press(void);
void on_Button_1_3_Long_Press(void);
void on_Button_2_3_Long_Press(void);
void on_Button_2_4_Long_Press(void);
void on_pushButton_NULL_Press(void);
/* Private typedef -----------------------------------------------------------*/


/* Private define ------------------------------------------------------------*/

UART_HandleTypeDef* p_huart_operation = &huart3;		 //调试串口 UART句柄

/* Private macro -------------------------------------------------------------*/


/* Private variables ---------------------------------------------------------*/

static uint8_t Operation_State_Machine = 0;		//	状态机	

static uint8_t Operation_Menu_Value = 0;			//	菜单值	


static uint16_t Operation_Addr_Value = 0;			//	地址	
static uint16_t Operation_Baud_Rate = 0;			//	波特率	
static uint16_t Operation_Shield_Value = 0;		//	控制方式	
static uint16_t Operation_Motor_Poles = 0;		//	电机极数	
static uint16_t Operation_Speed_Mode = 0;			//	转速方式  0：转速   1：功率	
//static uint16_t Operation_Breath_Light_Max = 0;		//	光圈亮度	
// 发送缓冲区
//uint8_t operation_send_buffer[24] = {0};

#ifdef CM_GERMANY_ONE_EXTERNAL_PNEUMATIC_BUTTON
// 短按 槽函数
void (*p_Operation_Button[CALL_OUT_NUMBER_MAX])(void) = {
	on_Button_1_clicked,  on_Button_2_clicked,  on_Button_3_clicked,  on_Button_4_Short_Press,
	on_Button_1_2_Short_Press, on_Button_1_3_Short_Press,
	on_Button_2_3_Short_Press, on_Button_2_4_Short_Press,
	on_pushButton_NULL_Press,on_pushButton_NULL_Press,on_pushButton_NULL_Press,
};

// 长按 槽函数
void (*p_Operation_Long_Press[CALL_OUT_NUMBER_MAX])(void) = {
	on_Button_1_Long_Press,  on_Button_2_Long_Press,  on_Button_3_Long_Press,  on_Button_4_Long_Press,
	on_Button_1_2_Long_Press, on_Button_1_3_Long_Press,
	on_Button_2_3_Long_Press, on_Button_2_4_Long_Press,
	on_pushButton_NULL_Press,on_Button_4_Long_Press,on_pushButton_NULL_Press,
};

#else
// 短按 槽函数
void (*p_Operation_Button[CALL_OUT_NUMBER_MAX])(void) = {
	on_Button_1_clicked,  on_Button_2_clicked,  on_Button_3_clicked,  on_Button_4_Short_Press,
	on_Button_1_2_Short_Press, on_Button_1_3_Short_Press,
	on_Button_2_3_Short_Press, on_Button_2_4_Short_Press,
	on_Button_4_Long_Press,on_pushButton_NULL_Press,on_pushButton_NULL_Press,
};

// 长按 槽函数
void (*p_Operation_Long_Press[CALL_OUT_NUMBER_MAX])(void) = {
	on_Button_1_Long_Press,  on_Button_2_Long_Press,  on_Button_3_Long_Press,  on_Button_4_Long_Press,
	on_Button_1_2_Long_Press, on_Button_1_3_Long_Press,
	on_Button_2_3_Long_Press, on_Button_2_4_Long_Press,
	on_pushButton_NULL_Press,on_pushButton_NULL_Press,on_pushButton_NULL_Press,
};

#endif


static uint16_t Baud_Rate_Value[OPERATION_BAUD_MAX] = {2400,4800,9600,1440};			//	波特率	
//static uint16_t Speed_Mode_Value[2] = {'r','P'};			//	转速模式	

static uint32_t button_cnt=0;
static uint32_t Sleep_Time_Cnt=0;

/* Private user code ---------------------------------------------------------*/


//测试用
extern TIM_HandleTypeDef htim1;


// 初始化
void App_Operation_Init(void)
{
	Operation_Addr_Value = Get_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_SLAVE_NODE_ADDRESS );
	if((Operation_Addr_Value > MODBUS_LOCAL_ADDRESS_MAX) || (Operation_Addr_Value < MODBUS_LOCAL_ADDRESS_MIX))
	{
		Operation_Addr_Value = MODBUS_LOCAL_ADDRESS;
		Set_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_SLAVE_NODE_ADDRESS, Operation_Addr_Value );
	}
	
	Operation_Baud_Rate = Get_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_SLAVE_BAUD_RATE );
	if(Operation_Baud_Rate > (OPERATION_BAUD_MAX-1))
	{
		Operation_Baud_Rate = MODBUS_BAUDRATE_DEFAULT;
		Set_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_SLAVE_BAUD_RATE, Operation_Baud_Rate );
	}
	
	Operation_Shield_Value = Get_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_SUPPORT_CONTROL_METHODS );
	if(Operation_Shield_Value > (OPERATION_SHIELD_MAX))
	{
		Operation_Shield_Value = (OPERATION_SHIELD_MAX);
		Set_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_SUPPORT_CONTROL_METHODS, Operation_Shield_Value );
	}
	
	Operation_Motor_Poles = Get_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_MOTOR_POLE_NUMBER );
	if(Operation_Motor_Poles > (OPERATION_POLES_MAX))
	{
		Operation_Motor_Poles = (OPERATION_POLES_MAX);
		Set_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_MOTOR_POLE_NUMBER, Operation_Motor_Poles );
	}
	
	Operation_Speed_Mode = Get_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_MOTOR_SPEED_MODE );
	if(Operation_Speed_Mode > (1))
	{
		Operation_Speed_Mode = (1);
		Set_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_MOTOR_SPEED_MODE, Operation_Speed_Mode );
	}
}

//static void _Delay(uint32_t mdelay)
//{
//	__HAL_TIM_SET_COUNTER(&htim1,0);
//	while(__HAL_TIM_GET_COUNTER(&htim1) < mdelay);
//}

//------------------- 显示屏 & 接口 ----------------------------
/*
******************************************************************************
Display_Show_Number	

显示当前故障编号， 0-100
******************************************************************************
*/  
void Display_Oper_Number(uint8_t no)
{
	if(no > 100)
		no = 100;
//-------------------- 电机状态解析 ----------------------------
	TM1621_Show_Symbol(TM1621_COORDINATE_SPEED_HUNDRED, GET_NUMBER_HUNDRED_DIGIT(no));
	
	TM1621_display_number(TM1621_COORDINATE_SPEED_HIGH, GET_NUMBER_TEN_DIGIT(no));
	TM1621_display_number(TM1621_COORDINATE_SPEED_LOW, GET_NUMBER_ONE_DIGIT(no));
	
	
	//TM1621_LCD_Redraw();
}
/*
******************************************************************************
Display_Show_FaultCode

显示参数值
******************************************************************************
*/  
void Display_Oper_value(uint16_t value)
{
	TM1621_display_number(TM1621_COORDINATE_MIN_HIGH,  (value / 1000)%10);
	TM1621_display_number(TM1621_COORDINATE_MIN_LOW,  	(value / 100)%10);
	
	TM1621_display_number(TM1621_COORDINATE_SEC_HIGH,  	(value / 10)%10);
	TM1621_display_number(TM1621_COORDINATE_SEC_LOW,  	(value % 10));
	//TM1621_LCD_Redraw();
}
/*
******************************************************************************
Display_Show_FaultCode

显示 字母
******************************************************************************
*/  
void Display_Oper_Letter(uint8_t value)
{
	
	TM1621_display_number(TM1621_COORDINATE_MIN_HIGH,  	0xFF);
	TM1621_display_number(TM1621_COORDINATE_MIN_LOW,  	0xFF);
	
	TM1621_display_number(TM1621_COORDINATE_SEC_HIGH,  	0xFF);
	TM1621_display_Letter(TM1621_COORDINATE_SEC_LOW,  	value);
	//TM1621_LCD_Redraw();
}

/*
******************************************************************************
Display_Show_Sum

隐藏模式
******************************************************************************
*/  
void Display_Mode_Hide(void)
{
	TM1621_display_number(TM1621_COORDINATE_MODE_HIGH,  0xFF);
	
	TM1621_display_number(TM1621_COORDINATE_MODE_LOW,  0xFF);
	
	//TM1621_LCD_Redraw();
}
/*
******************************************************************************
Display_Mode_Show

显示模式
******************************************************************************
*/  
void Display_Mode_Show(uint8_t sum)
{
	TM1621_display_number(TM1621_COORDINATE_MODE_HIGH, (sum/10)%10);
	TM1621_display_number(TM1621_COORDINATE_MODE_LOW,  	sum%10);
}
/*
******************************************************************************
Display_Information_Show

机型码 & 拨码
******************************************************************************
*/  
void Display_Information_Show(uint8_t type,uint16_t code)
{
	uint16_t code_num = 0;
	uint16_t Dial_Type_Code = 0;
	char show_mapping[9] = {0};
	uint16_t code_array[4] = {240,200,160,100};
	
	if(code == 0xFF)
		code_num = 0;
	else if(code < 4)
		code_num = code_array[code]*2;
	else
		code_num = code_array[0]*2;
	
	//背光
	TM1621_BLACK_ON();
	
	Display_Mode_Show(code);
	
	Display_Oper_Number(type);
	
	// time
	if(code_num == 0)
	{
		TM1621_display_number(TM1621_COORDINATE_MIN_HIGH, 0xFF);	
		TM1621_display_number(TM1621_COORDINATE_MIN_LOW, 	0xFF);
		TM1621_display_number(TM1621_COORDINATE_SEC_HIGH, 0xFF);
		TM1621_display_number(TM1621_COORDINATE_SEC_LOW,  0xFF);
	}
	else
	{
		TM1621_display_Letter(TM1621_COORDINATE_MIN_HIGH, 'H');	
		if(code_num < 100)
		{
			TM1621_display_number(TM1621_COORDINATE_MIN_LOW, 	0xFF);
			TM1621_display_number(TM1621_COORDINATE_SEC_HIGH,  (code_num/10)%10);
			TM1621_display_number(TM1621_COORDINATE_SEC_LOW,  (code_num)%10);
		}
		else
		{
			TM1621_display_number(TM1621_COORDINATE_MIN_LOW, 	(code_num/100)%10);
			TM1621_display_number(TM1621_COORDINATE_SEC_HIGH, (code_num/10)%10);
			TM1621_display_number(TM1621_COORDINATE_SEC_LOW,  (code_num)%10);
		}
	}
	TM1621_Show_Symbol(STATUS_BIT_POINT, 		0);
	TM1621_Show_Symbol(TM1621_COORDINATE_SPEED_HUNDRED, 		0);

	Dial_Type_Code = (((SYSTEM_PRODUCT_PROJECT_NAME)%10)*1000) + SYSTEM_PRODUCT_MODEL_CODE;
	sprintf(show_mapping,"%02d%02d%04d",System_Dial_Switch,06,Dial_Type_Code);
	
	Set_DataValue_Len(MB_FUNC_READ_INPUT_REGISTER,MB_LCD_MAPPING_MODE,(uint8_t *)show_mapping,8);
	Set_DataAddr_Value(MB_FUNC_READ_INPUT_REGISTER, MB_LCD_MAPPING_SYMBOL, 0);
	TM1621_LCD_Redraw();
}

/***********************************************************************
*		显示 函数总入口
*
*
***********************************************************************/
void Lcd_Show_Operation(uint8_t type, uint16_t num)
{
	char show_mapping[9] = {0};
#ifndef SYSTEM_DRIVER_BOARD_TOOL
	if(System_is_Operation() == 0)
	{
			return ;
	}
#endif
	//背光
	TM1621_BLACK_ON();
	
	// sum
	Display_Oper_Number(type);
#ifdef OPERATION_SPEED_MODE
	//字母
	if(type == OPERATION_SPEED_MODE)
		Display_Oper_Letter(num);
	else
#endif
		Display_Oper_value(num);
	
	//版本号显示小数点
#ifdef EXTERNAL_EMBED_EXTERNAL_SCREEN				// 外挂屏幕
	if((type == OPERATION_DISPLAY_VERSION) || (type == OPERATION_DEIVES_CTRL_VERSION) || (type == OPERATION_DEIVES_VERSION)
		|| (type == OPERATION_DEIVES_CTRL_02_VERSION) || (type == OPERATION_DEIVES_02_VERSION))
	{
		if(type == OPERATION_DISPLAY_VERSION)
			Display_Mode_Show((*p_Software_Version_low)&0xFF);
		else if(type == OPERATION_DEIVES_CTRL_VERSION)
			Display_Mode_Show((*p_Drive_Ctrl_Software_Version_low)&0xFF);
		else if(type == OPERATION_DEIVES_VERSION)
			Display_Mode_Hide();
			//Display_Mode_Show((Embed_System_Drive_Version_01)&0xFF);
		else if(type == OPERATION_DEIVES_CTRL_02_VERSION)
			Display_Mode_Show((*p_Drive_Ctrl_02_Software_Version_low)&0xFF);
		else if(type == OPERATION_DEIVES_02_VERSION)
			Display_Mode_Hide();
			//Display_Mode_Show((Embed_System_Drive_Version_02)&0xFF);
		
		Lcd_Display_Symbol(STATUS_BIT_POINT);
		Set_DataAddr_Value(MB_FUNC_READ_INPUT_REGISTER, MB_LCD_MAPPING_SYMBOL, 8);
	}
	else
	{
		Display_Mode_Hide();
		Lcd_Display_Symbol(0);
		Set_DataAddr_Value(MB_FUNC_READ_INPUT_REGISTER, MB_LCD_MAPPING_SYMBOL, 0);
	}
	
	if(type == OPERATION_DISPLAY_VERSION)
	{
		sprintf(show_mapping,"%02d%02d%04d",(*p_Software_Version_low)&0xFF,type,num);
	}
	else
	{
		sprintf(show_mapping,"%02d%02d%04d",0,type,num);
		show_mapping[0] = 0xFF;
		show_mapping[1] = 0xFF;
	}
	Set_DataValue_Len(MB_FUNC_READ_INPUT_REGISTER,MB_LCD_MAPPING_MODE,(uint8_t *)show_mapping,8);

	TM1621_LCD_Redraw();
#endif
	return;
}




//------------------- 切换模式  ----------------------------

// 进入操作菜单
void To_Operation_Menu(void)
{
	Sleep_Time_Clean();
	Set_Software_Version();
	// 操作 菜单
	App_Operation_Init();
	//功能暂停, 电机关闭
	Set_System_State_Machine(OPERATION_MENU_STATUS);
#ifdef OPERATION_P5_ACCELERATION
	Operation_State_Machine = OPERATION_P5_ACCELERATION;			//	状态机	
  Operation_Menu_Value = *p_Surf_Mode_Info_Acceleration;		//	菜单值	
#else
	Operation_State_Machine = OPERATION_ADDR_SET;		//	状态机	
  Operation_Menu_Value = Operation_Addr_Value;		//	菜单值
#endif
	Lcd_Show_Operation( Operation_State_Machine, Operation_Menu_Value);

}

/* Private function prototypes -----------------------------------------------*/

void Sleep_Time_Count(uint8_t no)
{
	Sleep_Time_Cnt += no;
}

void Sleep_Time_Clean(void)
{
	Sleep_Time_Cnt = 0;
}

uint8_t Check_Sleep_Time_Out(void)
{
	if(Sleep_Time_Cnt > OPERATION_CALL_OUT_TIME)
		return 1;
	else
		return 0;
}

void Operation_Data_Save(void)
{
#ifdef OPERATION_P5_ACCELERATION
	Set_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_SUPPORT_CONTROL_METHODS, Operation_Shield_Value );
#endif
#ifdef OPERATION_SPEED_MODE
			Set_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_MOTOR_SPEED_MODE, Operation_Speed_Mode );
#endif
#ifdef OPERATION_MOTOR_POLES
			Set_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_MOTOR_POLE_NUMBER, Operation_Motor_Poles );
#endif
#ifdef OPERATION_BREATH_LIGHT_MAX
			Set_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_MOTOR_BREATH_LIGHT_MAX, Operation_Breath_Light_Max );
#endif
	Set_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_SLAVE_NODE_ADDRESS, Operation_Addr_Value );
	Set_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_SLAVE_BAUD_RATE, Operation_Baud_Rate );
	Set_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_SUPPORT_CONTROL_METHODS, Operation_Shield_Value );
	
#ifdef EXTERNAL_EMBED_EXTERNAL_SCREEN
	Freertos_TaskSuspend_Rs485_Main();
	osDelay(300);
	Rs485_Main_Send_Parameter(MAIN_MODBUS_ADAPTER_BOARD_ADDR);//下发 参数
	Rs485_Main_Send_Parameter(MAIN_MODBUS_ADAPTER_02_BOARD_ADDR);//下发 参数
	osDelay(300);
	Freertos_TaskSuspend_Rs485_Main();
#endif

	//保存 flash
	Write_MbBuffer_Now();
}

/* Private user code ---------------------------------------------------------*/
//------------------- 按键回调 ----------------------------

// ① 档位键
static void on_Button_1_clicked(void)
{
	button_cnt = 0;
	Buzzer_Click_On();
	Sleep_Time_Clean();
#ifdef OPERATION_P5_ACCELERATION
	if(Operation_State_Machine == OPERATION_P5_ACCELERATION)
	{
		if(*p_Surf_Mode_Info_Acceleration < 4)
			(*p_Surf_Mode_Info_Acceleration)++;
		else
			*p_Surf_Mode_Info_Acceleration = 1;
		
		Lcd_Show_Operation( Operation_State_Machine, *p_Surf_Mode_Info_Acceleration);
	}
	else if(Operation_State_Machine == OPERATION_P5_100_TIME)
	{
		if(*p_Surf_Mode_Info_High_Time < 60)
			(*p_Surf_Mode_Info_High_Time)++;
		else
			*p_Surf_Mode_Info_High_Time = 1;
		
		Lcd_Show_Operation( Operation_State_Machine, *p_Surf_Mode_Info_High_Time);
	}
	else if(Operation_State_Machine == OPERATION_P5_0_TIME)
	{
		if(*p_Surf_Mode_Info_Low_Time < 60)
			(*p_Surf_Mode_Info_Low_Time)++;
		else
			*p_Surf_Mode_Info_Low_Time = 1;
		
		Lcd_Show_Operation( Operation_State_Machine, *p_Surf_Mode_Info_Low_Time);
	}
#endif
	//------- 地址
	if(Operation_State_Machine == OPERATION_ADDR_SET)
	{
		if(Operation_Addr_Value < MODBUS_LOCAL_ADDRESS_MAX)
			(Operation_Addr_Value)++;
		else
			Operation_Addr_Value = MODBUS_LOCAL_ADDRESS_MIX;
		
		Lcd_Show_Operation( Operation_State_Machine, Operation_Addr_Value);
	}
	//------- 波特率
	else if(Operation_State_Machine == OPERATION_BAUD_RATE)
	{
		if(Operation_Baud_Rate < (OPERATION_BAUD_MAX-1))
			(Operation_Baud_Rate)++;
		else
			Operation_Baud_Rate = 0;
		
		Lcd_Show_Operation( Operation_State_Machine, Baud_Rate_Value[Operation_Baud_Rate]);
	}
	//------- 转速模式
#ifdef OPERATION_SPEED_MODE
	else if(Operation_State_Machine == OPERATION_SPEED_MODE)
	{
		if(Operation_Speed_Mode < 1)
			(Operation_Speed_Mode)++;
		else
			Operation_Speed_Mode = 0;
		
		Lcd_Show_Operation( Operation_State_Machine, Speed_Mode_Value[Operation_Speed_Mode]);
	}
#endif
#ifdef OPERATION_MOTOR_POLES
	//------- 电机 极数
	else if(Operation_State_Machine == OPERATION_MOTOR_POLES)
	{
		if(Operation_Motor_Poles < OPERATION_POLES_MAX)
			(Operation_Motor_Poles)++;
		else
			Operation_Motor_Poles = OPERATION_POLES_MIX;
		
		Lcd_Show_Operation( Operation_State_Machine, Operation_Motor_Poles);
	}
#endif
	//------- 屏蔽 方式
	else if(Operation_State_Machine == OPERATION_SHIELD_MENU)
	{
		if(Operation_Shield_Value < OPERATION_SHIELD_MAX)
			(Operation_Shield_Value)++;
		else
			Operation_Shield_Value = 0;
		
		Lcd_Show_Operation( Operation_State_Machine, Operation_Shield_Value);
	}
#ifdef OPERATION_BREATH_LIGHT_MAX
	//------- 光圈亮度
	if(Operation_State_Machine == OPERATION_BREATH_LIGHT_MAX)
	{
		if(Operation_Breath_Light_Max < 500)
			(Operation_Breath_Light_Max)+= 10;
		else
			Operation_Breath_Light_Max = 0;
		
		Lcd_Show_Operation( Operation_State_Machine, Operation_Breath_Light_Max);
	}
#endif
}

// ② 时间键
static void on_Button_2_clicked(void)
{
	button_cnt = 0;
	Buzzer_Click_On();
	Sleep_Time_Clean();
#ifdef OPERATION_P5_ACCELERATION
	if(Operation_State_Machine == OPERATION_P5_ACCELERATION)
	{
		if(*p_Surf_Mode_Info_Acceleration > 1)
			(*p_Surf_Mode_Info_Acceleration)--;
		else
			*p_Surf_Mode_Info_Acceleration = 4;
		
		Lcd_Show_Operation( Operation_State_Machine, *p_Surf_Mode_Info_Acceleration);
	}
	else if(Operation_State_Machine == OPERATION_P5_100_TIME)
	{
		if(*p_Surf_Mode_Info_High_Time > 1)
			(*p_Surf_Mode_Info_High_Time)--;
		else
			*p_Surf_Mode_Info_High_Time = 60;
		
		Lcd_Show_Operation( Operation_State_Machine, *p_Surf_Mode_Info_High_Time);
	}
	else if(Operation_State_Machine == OPERATION_P5_0_TIME)
	{
		if(*p_Surf_Mode_Info_Low_Time > 1)
			(*p_Surf_Mode_Info_Low_Time)--;
		else
			*p_Surf_Mode_Info_Low_Time = 60;
		
		Lcd_Show_Operation( Operation_State_Machine, *p_Surf_Mode_Info_Low_Time);
	}
#endif
	//------- 地址
	if(Operation_State_Machine == OPERATION_ADDR_SET)
	{
		if(Operation_Addr_Value > MODBUS_LOCAL_ADDRESS_MIX)
			(Operation_Addr_Value)--;
		else
			Operation_Addr_Value = MODBUS_LOCAL_ADDRESS_MAX;
		
		Lcd_Show_Operation( Operation_State_Machine, Operation_Addr_Value);
	}
	//------- 波特率
	else if(Operation_State_Machine == OPERATION_BAUD_RATE)
	{
		if(Operation_Baud_Rate > 0)
			(Operation_Baud_Rate)--;
		else
			Operation_Baud_Rate = (OPERATION_BAUD_MAX-1);
		
		Lcd_Show_Operation( Operation_State_Machine, Baud_Rate_Value[Operation_Baud_Rate]);
	}
	//------- 转速 模式
#ifdef OPERATION_SPEED_MODE
	else if(Operation_State_Machine == OPERATION_SPEED_MODE)
	{
		if(Operation_Speed_Mode < 1)
			(Operation_Speed_Mode)++;
		else
			Operation_Speed_Mode = 0;
		
		Lcd_Show_Operation( Operation_State_Machine, Speed_Mode_Value[Operation_Speed_Mode]);
	}
#endif
#ifdef OPERATION_MOTOR_POLES
	//------- 电机 极数
	else if(Operation_State_Machine == OPERATION_MOTOR_POLES)
	{
		if(Operation_Motor_Poles > OPERATION_POLES_MIX)
			(Operation_Motor_Poles)--;
		else
			Operation_Motor_Poles = OPERATION_POLES_MAX;
		
		Lcd_Show_Operation( Operation_State_Machine, Operation_Motor_Poles);
	}
#endif
	//------- 屏蔽 方式
	else if(Operation_State_Machine == OPERATION_SHIELD_MENU)
	{
		if(Operation_Shield_Value > 0)
			(Operation_Shield_Value)--;
		else
			Operation_Shield_Value = OPERATION_SHIELD_MAX;
		
		Lcd_Show_Operation( Operation_State_Machine, Operation_Shield_Value);
	}
#ifdef OPERATION_BREATH_LIGHT_MAX
	//------- 光圈亮度
	if(Operation_State_Machine == OPERATION_BREATH_LIGHT_MAX)
	{
		if(Operation_Breath_Light_Max > 10)
			(Operation_Breath_Light_Max)-=10;
		else
			Operation_Breath_Light_Max = 500;
		
		Lcd_Show_Operation( Operation_State_Machine, Operation_Breath_Light_Max);
	}
#endif
}

// ③ 模式键
static void on_Button_3_clicked(void)
{
	button_cnt = 0;
	Buzzer_Click_On();
	Sleep_Time_Clean();
#ifdef EXTERNAL_EMBED_EXTERNAL_SCREEN				// 外挂屏幕
	switch(Operation_State_Machine)
	{
		case OPERATION_ADDR_SET:
			Operation_State_Machine = OPERATION_BAUD_RATE;
			Lcd_Show_Operation( Operation_State_Machine, Baud_Rate_Value[Operation_Baud_Rate]);
		break;
		case OPERATION_BAUD_RATE:
			Operation_State_Machine = OPERATION_SHIELD_MENU;
			Lcd_Show_Operation( Operation_State_Machine, Operation_Shield_Value);
		break;

		case OPERATION_SHIELD_MENU:
			Operation_State_Machine = OPERATION_DISPLAY_VERSION;
			
			Lcd_Show_Operation( Operation_State_Machine, ((*p_Software_Version_high)*100 + ((*p_Software_Version_low)>>8)));
		break;
		
		//========================== 板 01 =======================================================
		case OPERATION_DISPLAY_VERSION:
			//驱动控制板
			Operation_State_Machine = OPERATION_DEIVES_CTRL_VERSION;
			Lcd_Show_Operation( Operation_State_Machine, ((*p_Drive_Ctrl_Software_Version_high)*100 + ((*p_Drive_Ctrl_Software_Version_low)>>8)));
		break;
		case OPERATION_DEIVES_CTRL_VERSION:
			//驱动板
			Operation_State_Machine = OPERATION_MACHINE_MODEL;
			Lcd_Show_Operation( Operation_State_Machine, (((Embed_System_Drive_Version_01>>16)&0xFF)*100 + ((Embed_System_Drive_Version_01>>8)&0xFF)*10 + ((Embed_System_Drive_Version_01)&0xFF)));
		break;
		/*case OPERATION_DEIVES_VERSION:
			//机型码 & 拨码状态
			Operation_State_Machine = OPERATION_MACHINE_MODEL;
			Display_Information_Show(Operation_State_Machine,System_Model_Code_01);
		break;*/
		
		//========================== 板 02 =======================================================
		case OPERATION_MACHINE_MODEL:
			//驱动控制板
			Operation_State_Machine = OPERATION_DEIVES_CTRL_02_VERSION;
			Lcd_Show_Operation( Operation_State_Machine, ((*p_Drive_Ctrl_02_Software_Version_high)*100 + ((*p_Drive_Ctrl_02_Software_Version_low)>>8)));
		break;
		case OPERATION_DEIVES_CTRL_02_VERSION:
			Operation_State_Machine = OPERATION_DEIVES_02_VERSION;
			//驱动板
			Lcd_Show_Operation( Operation_State_Machine, (((Embed_System_Drive_Version_02>>16)&0xFF)*100 + ((Embed_System_Drive_Version_02>>8)&0xFF)*10 + ((Embed_System_Drive_Version_02)&0xFF)));
		break;
		/*case OPERATION_DEIVES_02_VERSION:
			//机型码 & 拨码状态
			Operation_State_Machine = OPERATION_MACHINE_02_MODEL;
			Display_Information_Show(Operation_State_Machine,System_Model_Code_02);
		break;*/
		//=================================================================================

		default:
			Operation_State_Machine = OPERATION_ADDR_SET;
			Lcd_Show_Operation( Operation_State_Machine, Operation_Addr_Value);
		
		break;
	}
#endif
}


// ④ 开机键  短按
static void on_Button_4_Short_Press(void)
{
	Buzzer_Click_On();
	Sleep_Time_Clean();
	
	Operation_Data_Save();

	//Dev_Check_Control_Methods();

	//mcu_reset_wifi();// 复位模组
	SysSoftReset();// 软件复位
}

// ① + ③  组合键  短按   切换档位 100级 or 5级
static void on_Button_1_2_Short_Press(void)
{

}

// ① + ③  组合键  短按   切换档位 100级 or 5级
static void on_Button_1_3_Short_Press(void)
{

}


// ② + ③  组合键  短按   
static void on_Button_2_3_Short_Press(void)
{
}

// ② + ④  组合键  短按
static void on_Button_2_4_Short_Press(void)
{
}

//------------------- 按键回调   长按 ----------------------------

static void on_Button_1_Long_Press(void)
{
	static uint8_t Button_1_delay_cnt = 0;
	//刷太快了  20ms
	if(Button_1_delay_cnt++ < KEY_LONG_PRESS_STEP)
		return;
	Button_1_delay_cnt = 0;
			
	Sleep_Time_Clean();
#ifdef OPERATION_P5_ACCELERATION
	if(Operation_State_Machine == OPERATION_P5_100_TIME)
	{
		if(*p_Surf_Mode_Info_High_Time < 60)
			(*p_Surf_Mode_Info_High_Time)++;
		else
			*p_Surf_Mode_Info_High_Time = 1;
		
		Lcd_Show_Operation( Operation_State_Machine, *p_Surf_Mode_Info_High_Time);
	}
	else if(Operation_State_Machine == OPERATION_P5_0_TIME)
	{
		if(*p_Surf_Mode_Info_Low_Time < 60)
			(*p_Surf_Mode_Info_Low_Time)++;
		else
			*p_Surf_Mode_Info_Low_Time = 1;
		
		Lcd_Show_Operation( Operation_State_Machine, *p_Surf_Mode_Info_Low_Time);
	}
#endif
	if(Operation_State_Machine == OPERATION_ADDR_SET)
	{
		if(Operation_Addr_Value < MODBUS_LOCAL_ADDRESS_MAX)
		{
//			button_cnt++;
//			if(button_cnt > 5)
//			{
//				(Operation_Addr_Value) += 5;
//			}
//			else if(button_cnt > 10)
//				(Operation_Addr_Value) += 10;
//			else
				(Operation_Addr_Value)++;
			
			if(Operation_Addr_Value > MODBUS_LOCAL_ADDRESS_MAX)
				Operation_Addr_Value = MODBUS_LOCAL_ADDRESS_MAX;
		}
		else
			Operation_Addr_Value = MODBUS_LOCAL_ADDRESS_MIX;
		
		Lcd_Show_Operation( Operation_State_Machine, Operation_Addr_Value);
	}
	else if(Operation_State_Machine == OPERATION_BAUD_RATE)
	{
		if(button_cnt++ > 5)
		{
			button_cnt = 0;
			if(Operation_Baud_Rate < (OPERATION_BAUD_MAX-1))
				(Operation_Baud_Rate)++;
			else
				Operation_Baud_Rate = 0;
			
			Lcd_Show_Operation( Operation_State_Machine, Baud_Rate_Value[Operation_Baud_Rate]);
		}
	}
	else if(Operation_State_Machine == OPERATION_SHIELD_MENU)
	{
		if(button_cnt++ > 3)
		{
			button_cnt = 0;
			if(Operation_Shield_Value < OPERATION_SHIELD_MAX)
				(Operation_Shield_Value)++;
			else
				Operation_Shield_Value = 0;
			
			Lcd_Show_Operation( Operation_State_Machine, Operation_Shield_Value);
		}
	}
#ifdef OPERATION_BREATH_LIGHT_MAX
	else if(Operation_State_Machine == OPERATION_BREATH_LIGHT_MAX)
	{
		if(Operation_Breath_Light_Max < 500)
		{
			button_cnt++;
			if(button_cnt > 5)
			{
				(Operation_Breath_Light_Max) += 5;
			}
			else if(button_cnt > 10)
				(Operation_Breath_Light_Max) += 10;
			else
				(Operation_Breath_Light_Max)++;
			
			if(Operation_Breath_Light_Max > 500)
				Operation_Breath_Light_Max = 500;
		}
		else
			Operation_Breath_Light_Max = 0;
		
		Lcd_Show_Operation( Operation_State_Machine, Operation_Breath_Light_Max);
	}
#endif
}

static void on_Button_2_Long_Press(void)
{
	static uint8_t Button_2_delay_cnt = 0;
	//刷太快了  20ms
	if(Button_2_delay_cnt++ < KEY_LONG_PRESS_STEP)
		return;
	Button_2_delay_cnt = 0;
	
	Sleep_Time_Clean();
#ifdef OPERATION_P5_ACCELERATION
	if(Operation_State_Machine == OPERATION_P5_100_TIME)
	{
		if(*p_Surf_Mode_Info_High_Time > 1)
			(*p_Surf_Mode_Info_High_Time)--;
		else
			*p_Surf_Mode_Info_High_Time = 60;
		
		Lcd_Show_Operation( Operation_State_Machine, *p_Surf_Mode_Info_High_Time);
	}
	else if(Operation_State_Machine == OPERATION_P5_0_TIME)
	{
		if(*p_Surf_Mode_Info_Low_Time > 1)
			(*p_Surf_Mode_Info_Low_Time)--;
		else
			*p_Surf_Mode_Info_Low_Time = 60;
		
		Lcd_Show_Operation( Operation_State_Machine, *p_Surf_Mode_Info_Low_Time);
	}
#endif
	if(Operation_State_Machine == OPERATION_ADDR_SET)
	{
		if(Operation_Addr_Value > MODBUS_LOCAL_ADDRESS_MIX)
		{
//			button_cnt++;
//			if(button_cnt > 5)
//			{
//				(Operation_Addr_Value) -= 5;
//			}
//			else if(button_cnt > 10)
//			{
//				(Operation_Addr_Value) -= 10;
//			}
//			else
				(Operation_Addr_Value)--;
			
		}
		else
			Operation_Addr_Value = MODBUS_LOCAL_ADDRESS_MAX;
		
		Lcd_Show_Operation( Operation_State_Machine, Operation_Addr_Value);
	}
	else if(Operation_State_Machine == OPERATION_BAUD_RATE)
	{
		if(button_cnt++ > 3)
		{
			button_cnt = 0;
			if(Operation_Baud_Rate > 0)
				(Operation_Baud_Rate)--;
			else
				Operation_Baud_Rate = (OPERATION_BAUD_MAX-1);
			
			Lcd_Show_Operation( Operation_State_Machine, Baud_Rate_Value[Operation_Baud_Rate]);
		}
	}
	else if(Operation_State_Machine == OPERATION_SHIELD_MENU)
	{
		if(button_cnt++ > 5)
		{
			button_cnt = 0;
			if(Operation_Shield_Value > 0)
				(Operation_Shield_Value)--;
			else
				Operation_Shield_Value = OPERATION_SHIELD_MAX;
			
			Lcd_Show_Operation( Operation_State_Machine, Operation_Shield_Value);
		}
	}
#ifdef OPERATION_BREATH_LIGHT_MAX
	else if(Operation_State_Machine == OPERATION_BREATH_LIGHT_MAX)
	{
		if(Operation_Breath_Light_Max > 0)
		{
			button_cnt++;
			if(button_cnt > 5)
			{
				(Operation_Breath_Light_Max) -= 5;
			}
			else if(button_cnt > 10)
			{
				(Operation_Breath_Light_Max) -= 10;
			}
			else
				(Operation_Breath_Light_Max)--;
			
		}
		else
			Operation_Breath_Light_Max = 500;
		
		Lcd_Show_Operation( Operation_State_Machine, Operation_Breath_Light_Max);
	}
#endif
}

static void on_Button_3_Long_Press(void)
{
}


static void on_Button_4_Long_Press(void)
{
	Buzzer_Click_Long_On(1);
	Sleep_Time_Clean();
	System_Power_Off();
}

static void on_Button_1_2_Long_Press(void)
{
}

static void on_Button_1_3_Long_Press(void)
{
}

// 恢复出厂设置
static void on_Button_2_3_Long_Press(void)
{

}

//
static void on_Button_2_4_Long_Press(void)
{

}
//================================== 空键
static void on_pushButton_NULL_Press(void)
{
}
