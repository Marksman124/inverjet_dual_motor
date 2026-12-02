/**
******************************************************************************
* @file				display.c
* @brief			显示模块  显示模块本身不占用线程,由其它线程任务调用
*
* @author			WQG
* @versions		v1.0
* @date				2024-6-15
******************************************************************************
*/

/* Includes ------------------------------------------------------------------*/
#include "display.h"
#include "tm1621.h"
#include "key.h"
#include "wifi.h"
#include "debug_protocol.h"
#include "Breath_light.h"

/* Private includes ----------------------------------------------------------*/


/* Private typedef -----------------------------------------------------------*/


/* Private define ------------------------------------------------------------*/
UART_HandleTypeDef* p_huart_display = &huart3;		 //调试串口 UART句柄

/* Private macro -------------------------------------------------------------*/


/* Private variables ---------------------------------------------------------*/

// 显示图标
uint8_t LCD_Show_Bit;

// 发送缓冲区
uint8_t send_buffer[24] = {0};

/* Private function prototypes -----------------------------------------------*/


/* Private user code ---------------------------------------------------------*/
//------------------- 硬件 & 驱动 ----------------------------
// 初始化
void App_Display_Init(void)
{
	
	App_State_Machine_Init();
	
	LCD_Show_Bit = 0;
	
	Led_Button_On(0x0F);	// 按键
}
//------------------- 显示屏 & 接口 ----------------------------
/*
******************************************************************************
Display_Show_Speed	

显示速度， 0-100
******************************************************************************
*/  
void Display_Show_Speed(uint8_t speed)
{
	if(speed > 100)
		speed = 100;
	
	TM1621_Show_Symbol(TM1621_COORDINATE_SPEED_HUNDRED, GET_NUMBER_HUNDRED_DIGIT(speed));
	if(speed <10)
		TM1621_display_number(TM1621_COORDINATE_SPEED_HIGH, 0xFF);
	else	
		TM1621_display_number(TM1621_COORDINATE_SPEED_HIGH, GET_NUMBER_TEN_DIGIT(speed));
	TM1621_display_number(TM1621_COORDINATE_SPEED_LOW, GET_NUMBER_ONE_DIGIT(speed));
	
	
	//TM1621_LCD_Redraw();
}
/*
******************************************************************************
Display_Show_Min	

显示分钟， 0-99
******************************************************************************
*/  
void Display_Show_Min(uint8_t min)
{
	TM1621_display_number(TM1621_COORDINATE_MIN_HIGH, GET_NUMBER_TEN_DIGIT(min));
	TM1621_display_number(TM1621_COORDINATE_MIN_LOW,  GET_NUMBER_ONE_DIGIT(min));
	
	//TM1621_LCD_Redraw();
}
/*
******************************************************************************
Display_Show_Sec	

显示 秒， 0-60
******************************************************************************
*/  
void Display_Show_Sec(uint8_t sec)
{
	TM1621_display_number(TM1621_COORDINATE_SEC_HIGH, GET_NUMBER_TEN_DIGIT(sec));
	TM1621_display_number(TM1621_COORDINATE_SEC_LOW, GET_NUMBER_ONE_DIGIT(sec));
	
	//TM1621_LCD_Redraw();
}

/*
******************************************************************************
Display_Show_Mode	

显示模式， P1~P3
******************************************************************************
*/  
void Display_Show_Mode(uint8_t mode)
{
	//字母 p
	TM1621_display_Letter(TM1621_COORDINATE_MODE_HIGH,  'P');
	
	TM1621_display_number(TM1621_COORDINATE_MODE_LOW,  GET_NUMBER_ONE_DIGIT(mode));
	
	//TM1621_LCD_Redraw();
}

/*
******************************************************************************
Display_Show_Auto	

显示模式， A5
******************************************************************************
*/  
void Display_Show_Auto(uint8_t mode)
{
	//字母 A
	TM1621_display_Letter(TM1621_COORDINATE_MODE_HIGH,  'A');
	
	TM1621_display_number(TM1621_COORDINATE_MODE_LOW,  GET_NUMBER_ONE_DIGIT(mode));
	
	//TM1621_LCD_Redraw();
}

//------------------- 显示屏 熄灭 & 接口 ----------------------------
/*
******************************************************************************
Display_Show_Speed	

隐藏 速度， 0-100
******************************************************************************
*/  
void Display_Hide_Speed(uint8_t para)
{
	if(para & (1<<2))
	{
		TM1621_Show_Symbol(TM1621_COORDINATE_SPEED_HUNDRED, 0);
		
	}
	if(para & (1<<1))
		TM1621_display_number(TM1621_COORDINATE_SPEED_HIGH, 0xFF);
	if(para & (1<<0))
		TM1621_display_number(TM1621_COORDINATE_SPEED_LOW, 0xFF);
}
/*
******************************************************************************
Display_Hide_Min	

隐藏 分钟  0-99
******************************************************************************
*/  
void Display_Hide_Min(uint8_t para)
{
	if(para & (1<<1))
		TM1621_display_number(TM1621_COORDINATE_MIN_HIGH, 0xFF);
	if(para & (1<<0))
		TM1621_display_number(TM1621_COORDINATE_MIN_LOW,  0xFF);
}
/*
******************************************************************************
Display_Hide_Sec	

隐藏 秒 0-60
******************************************************************************
*/  
void Display_Hide_Sec(uint8_t para)
{
	if(para & (1<<1))
		TM1621_display_number(TM1621_COORDINATE_SEC_HIGH, 0xFF);
	if(para & (1<<0))
		TM1621_display_number(TM1621_COORDINATE_SEC_LOW,  0xFF);
}

/*
******************************************************************************
Display_Hide_Mode	

隐藏 模式， P1~P3
******************************************************************************
*/  
void Display_Hide_Mode(uint8_t para)
{
	if(para & (1<<1))
		TM1621_display_number(TM1621_COORDINATE_MODE_HIGH, 0xFF);
	if(para & (1<<0))
		TM1621_display_number(TM1621_COORDINATE_MODE_LOW,  0xFF);
}

//------------------- 显示 & 界面 ----------------------------

void Lcd_Display_Symbol(uint8_t status_para)
{
	TM1621_Show_Symbol(TM1621_COORDINATE_BLUETOOTH, 		(status_para & STATUS_BIT_BLUETOOTH));
	TM1621_Show_Symbol(TM1621_COORDINATE_PERCENTAGE, 		(status_para & STATUS_BIT_PERCENTAGE));
	TM1621_Show_Symbol(TM1621_COORDINATE_WIFI, 					(status_para & STATUS_BIT_WIFI));
	TM1621_Show_Symbol(TM1621_COORDINATE_TIME_COLON, 		(status_para & STATUS_BIT_COLON));
	TM1621_Show_Symbol(TM1621_COORDINATE_DECIMAL_POINT, (status_para & STATUS_BIT_POINT));
	
	return;
}

void Lcd_Test(uint8_t num)
{
	Display_Show_Speed(num*11);
	Display_Show_Min((num*11));
	Display_Show_Sec((num*11));
	
	return;
}

void Lcd_Display(uint16_t speed, uint16_t time, uint8_t status_para, uint8_t mode)
{
	char show_mapping[9] = {0};
	
	//speed
	Display_Show_Speed(speed);
	// time
	Display_Show_Min(GET_TIME_MINUTE_DIGIT(time));
	Display_Show_Sec(GET_TIME_SECOND_DIGIT(time));
	// mode
	if(System_Mode_Free())
		Display_Show_Mode(SYSTEM_MODE_FREE_0);
	else if(System_Mode_Train())
		Display_Show_Mode(mode);
	else
	{
//#if IS_EMBED_SYSTEM_TYPE(SYSTEM_PRODUCT_PROJECT_NAME)
		if(Is_Active_Water_Mode_Now())
			Display_Show_Auto(SYSTEM_MODE_TRAIN_P5);
		else
//#endif
			Display_Hide_Mode(0xFF);
	}
	
	
	Lcd_Display_Symbol(status_para);
	
	sprintf(show_mapping,"P%01d%02d%02d%02d",mode,speed%100,GET_TIME_MINUTE_DIGIT(time),GET_TIME_SECOND_DIGIT(time));
	
	if(System_Mode_Time())
	{
		if(Is_Active_Water_Mode_Now())
		{
			show_mapping[0] = 'A';
			show_mapping[1] = '5';
		}
		else
		{
			show_mapping[0] = 0xFF;
			show_mapping[1] = 0xFF;
		}
	}
	if(speed < 10)
		show_mapping[2] = 0xFF;
	
	if(speed >= 100)
		Set_DataAddr_Value(MB_FUNC_READ_INPUT_REGISTER, MB_LCD_MAPPING_SYMBOL, 7);
	else
		Set_DataAddr_Value(MB_FUNC_READ_INPUT_REGISTER, MB_LCD_MAPPING_SYMBOL, 6);
	
	Set_DataValue_Len(MB_FUNC_READ_INPUT_REGISTER,MB_LCD_MAPPING_MODE,(uint8_t *)show_mapping,8);

	return;
}



// 息屏
void Lcd_Off(void)
{
	//背光
	TM1621_BLACK_OFF();
	TM1621_Show_Off();
	
	//TM1621_Show_Off();
	//Lcd_Display_Symbol( LCD_Show_Bit & LCD_SYMBOL_FOT_FAULT);
 	//TM1621_LCD_Redraw();
}


// 速度 熄灭
void Lcd_No_Speed(uint16_t time, uint8_t status_para, uint8_t mode)
{
	//speed
	Display_Hide_Speed(0xFF);
	// time
	Display_Show_Min(GET_TIME_MINUTE_DIGIT(time));
	Display_Show_Sec(GET_TIME_SECOND_DIGIT(time));
	
	// mode
	if(System_Mode_Free())
		Display_Show_Mode(SYSTEM_MODE_FREE_0);
	else if(System_Mode_Train())
		Display_Show_Mode(mode);
	else
		Display_Hide_Mode(0xFF);
	
	Lcd_Display_Symbol(status_para);
}

//------------------- 外部接口  ----------------------------
/***********************************************************************
*		显示 函数总入口
*
*
***********************************************************************/
void Lcd_Show(void)
{
	if(System_is_Error())
	{
		Lcd_Display_Symbol( LCD_Show_Bit & LCD_SYMBOL_FOT_FAULT);
		//TM1621_LCD_Redraw();
		return ;
	}
	if(System_is_Power_Off())
	{
		Lcd_Off();
		return ;
	}
	else if(System_is_Operation() || (IS_SELF_TEST_MODE()))
	{
			return ;
	}
	
	//背光
	TM1621_BLACK_ON();
	
	LCD_Refresh_Restore();//恢复刷新
	//
	Lcd_Display(*p_OP_ShowNow_Speed, *p_OP_ShowNow_Time, LCD_Show_Bit,Get_System_State_Mode());
	
	TM1621_LCD_Redraw();
}

/***********************************************************************
*		显示 升级
*
*
***********************************************************************/
void Lcd_Show_Upgradation(uint8_t sum, uint8_t num)
{
	//uint8_t schedule=0;
	
	//背光
	TM1621_BLACK_ON();
	

	//当前包
	//schedule = (num*100)/sum;
	
	Display_Show_Speed(num);
	TM1621_Show_Symbol(TM1621_COORDINATE_PERCENTAGE, 		1);
	//TM1621_Show_Symbol(TM1621_COORDINATE_BLUETOOTH, 		1);
	
	TM1621_Show_Symbol(TM1621_COORDINATE_TIME_COLON, 		0);
	TM1621_Show_Symbol(TM1621_COORDINATE_DECIMAL_POINT, 0);
	//TM1621_Show_Symbol(TM1621_COORDINATE_WIFI, 					0);
	
	
	//总包数
	TM1621_display_number(TM1621_COORDINATE_MODE_HIGH, (sum/10)%10);
	TM1621_display_number(TM1621_COORDINATE_MODE_LOW,  	sum%10);
	
	//界面
	TM1621_display_Letter(TM1621_COORDINATE_MIN_HIGH, 	'U');
	TM1621_display_Letter(TM1621_COORDINATE_MIN_LOW, 		'P');
	TM1621_display_Letter(TM1621_COORDINATE_SEC_HIGH,  	'd');
	TM1621_display_Letter(TM1621_COORDINATE_SEC_LOW,   	'A');

	TM1621_LCD_Redraw();
}


// 机型码 & 拨码
void Lcd_System_Information(void)
{
	uint16_t Dial_Switch_Test = 0;
	
	//背光
	TM1621_BLACK_ON();
	
	//	拨码开关
	System_Dial_Switch = Gpio_Get_Dial_Switch();
	Dial_Switch_Test = Get_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_COMM_TEST_DIAL_SWITCH);
	if(System_Dial_Switch == 0)
	{
		Dial_Switch_Test |= 1;
		Set_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_COMM_TEST_DIAL_SWITCH, Dial_Switch_Test);
	}
	else if(System_Dial_Switch == 0xF)
	{
		Dial_Switch_Test |= 0x08;
		Set_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_COMM_TEST_DIAL_SWITCH, Dial_Switch_Test);
	}
	
	TM1621_display_number(TM1621_COORDINATE_MODE_HIGH,  GET_NUMBER_TEN_DIGIT(System_Dial_Switch));
	TM1621_display_number(TM1621_COORDINATE_MODE_LOW,  GET_NUMBER_ONE_DIGIT(System_Dial_Switch));
#ifndef EXTERNAL_EMBED_EXTERNAL_SCREEN
	Set_DataAddr_Value(MB_FUNC_READ_INPUT_REGISTER , MB_MACHINE_MODEL_CODE, System_Dial_Switch);	//	机型码
	Set_DataAddr_Value(MB_FUNC_READ_INPUT_REGISTER , MB_MODBUS_RS485_VERSION, 1);
#endif
/*#if (SYSTEM_PRODUCT_PROJECT_NAME == PRODUCT_NAME_EXTERNAL_ELLIPTICAL_01)
	TM1621_display_Letter(TM1621_COORDINATE_SPEED_HIGH, 'S');
	TM1621_display_Letter(TM1621_COORDINATE_SPEED_LOW, 'J');
#else*/
	TM1621_display_number(TM1621_COORDINATE_SPEED_HIGH, (SYSTEM_PRODUCT_PROJECT_NAME/10)%10);
	TM1621_display_number(TM1621_COORDINATE_SPEED_LOW, (SYSTEM_PRODUCT_PROJECT_NAME)%10);

	// time
	TM1621_display_number(TM1621_COORDINATE_MIN_HIGH, 0xFF);
	TM1621_display_number(TM1621_COORDINATE_MIN_LOW,  (SYSTEM_PRODUCT_MODEL_CODE/100)%10);
	TM1621_display_number(TM1621_COORDINATE_SEC_HIGH,  (SYSTEM_PRODUCT_MODEL_CODE/10)%10);
	TM1621_display_number(TM1621_COORDINATE_SEC_LOW,  (SYSTEM_PRODUCT_MODEL_CODE)%10);
	
	Lcd_Display_Symbol(0);
	TM1621_Show_Symbol(TM1621_COORDINATE_SPEED_HUNDRED, 		0);
	
	TM1621_LCD_Redraw();
}

// 软件版本号
void Lcd_Show_Software_Version(void)
{
	uint16_t Dial_Switch_Test = 0;
	
	//背光
	TM1621_BLACK_ON();
	
	//	拨码开关
	System_Dial_Switch = Gpio_Get_Dial_Switch();
	Dial_Switch_Test = Get_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_COMM_TEST_DIAL_SWITCH);
	if(System_Dial_Switch == 0)
	{
		Dial_Switch_Test |= 1;
		Set_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_COMM_TEST_DIAL_SWITCH, Dial_Switch_Test);
	}
	else if(System_Dial_Switch == 0xF)
	{
		Dial_Switch_Test |= 0x08;
		Set_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_COMM_TEST_DIAL_SWITCH, Dial_Switch_Test);
	}
	
	TM1621_display_number(TM1621_COORDINATE_MODE_HIGH,  GET_NUMBER_TEN_DIGIT(System_Dial_Switch));
	TM1621_display_number(TM1621_COORDINATE_MODE_LOW,  GET_NUMBER_ONE_DIGIT(System_Dial_Switch));
	
#ifndef EXTERNAL_EMBED_EXTERNAL_SCREEN
	Set_DataAddr_Value(MB_FUNC_READ_INPUT_REGISTER , MB_MACHINE_MODEL_CODE, System_Dial_Switch);	//	机型码
	Set_DataAddr_Value(MB_FUNC_READ_INPUT_REGISTER , MB_MODBUS_RS485_VERSION, 1);
#endif

	TM1621_display_number(TM1621_COORDINATE_SPEED_HIGH, (VERSION_MAJOR/10)%10);
	TM1621_display_number(TM1621_COORDINATE_SPEED_LOW, (VERSION_MAJOR)%10);

	// time
	TM1621_display_number(TM1621_COORDINATE_MIN_HIGH, (VERSION_MINOR/10)%10);
	TM1621_display_number(TM1621_COORDINATE_MIN_LOW,  (VERSION_MINOR)%10);
	TM1621_display_number(TM1621_COORDINATE_SEC_HIGH, (VERSION_PATCH/10)%10);
	TM1621_display_number(TM1621_COORDINATE_SEC_LOW,  (VERSION_PATCH)%10);
	
	Lcd_Display_Symbol(STATUS_BIT_POINT);
	TM1621_Show_Symbol(TM1621_COORDINATE_SPEED_HUNDRED, 		0);
	
	TM1621_LCD_Redraw();
}

// 速度 熄灭
void Lcd_Speed_Off(void)
{
	//背光 关
	//TM1621_BLACK_OFF()
	//
	Lcd_No_Speed(*p_OP_ShowNow_Time, LCD_Show_Bit,Get_System_State_Mode());
	TM1621_LCD_Redraw();
}

// 降速 界面 2秒1刷
void Lcd_Show_Slow_Down(uint8_t value)
{
	
	TM1621_Show_Symbol(TM1621_COORDINATE_SPEED_HUNDRED, 0);
	TM1621_display_Letter(TM1621_COORDINATE_SPEED_HIGH, 'A');
	TM1621_display_number(TM1621_COORDINATE_SPEED_LOW, value);
	// time
	Display_Show_Min(GET_TIME_MINUTE_DIGIT(*p_OP_ShowNow_Time));
	Display_Show_Sec(GET_TIME_SECOND_DIGIT(*p_OP_ShowNow_Time));
	
	TM1621_LCD_Redraw();
}


/*
******************************************************************************
*	模式切换
******************************************************************************
*/

//-------------  To-->关机 ------------------------------------
void To_Power_Off(void)
{
	OUT_SELF_TEST_MODE();
	
	Set_System_State_Machine(POWER_OFF_STATUS);		// 状态机
	Set_OP_ShowNow_Speed(0);											// 当前速度
	*p_OP_ShowNow_Time = 0;												// 当前时间
	
	Special_Status_Bit = 0;

	Lcd_Off();
}

//-------------  To-->自由模式 ------------------------------------
void To_Free_Mode(uint8_t mode)
{
	//OUT_SELF_TEST_MODE();
	
	if(mode == 0)
		Special_Status_Delete(SPECIAL_BIT_SKIP_INITIAL);
	else
		Special_Status_Add(SPECIAL_BIT_SKIP_INITIAL);
	Special_Status_Delete(SPECIAL_BIT_SKIP_STARTING);
	
	Set_System_State_Machine(FREE_MODE_INITIAL);
	Set_System_State_Mode(SYSTEM_MODE_FREE_0);
	
	*p_OP_ShowLater = *p_OP_Free_Mode;

	Set_OP_ShowNow_Speed( p_OP_ShowLater->speed);
	*p_OP_ShowNow_Time  = p_OP_ShowLater->time;
	
	
	LCD_Show_Bit |= STATUS_BIT_PERCENTAGE;
	Lcd_Show();
}
//-------------  To-->自由模式 暂停------------------------------------
void To_Free_Mode_Pause(void)
{
	Special_Status_Delete(SPECIAL_BIT_SKIP_INITIAL);

	Special_Status_Delete(SPECIAL_BIT_SKIP_STARTING);
	
	Set_System_State_Machine(FREE_MODE_SUSPEND);
	Set_System_State_Mode(SYSTEM_MODE_FREE_0);
	
	*p_OP_ShowLater = *p_OP_Free_Mode;

	Set_OP_ShowNow_Speed( 0);
	*p_OP_ShowNow_Time  = p_OP_ShowLater->time;
	
	
	LCD_Show_Bit |= STATUS_BIT_PERCENTAGE;
	Lcd_Show();
}
//-------------  To-->定时模式 ------------------------------------
void To_Timing_Mode(void)
{
	Special_Status_Delete(SPECIAL_BIT_SKIP_INITIAL);
	Special_Status_Delete(SPECIAL_BIT_SKIP_STARTING);
	Set_System_State_Machine(TIMING_MODE_INITIAL);
	Set_System_State_Mode(SYSTEM_MODE_FREE_0);
	
	*p_OP_ShowLater = *p_OP_Timing_Mode;

	Set_OP_ShowNow_Speed( p_OP_ShowLater->speed);
	*p_OP_ShowNow_Time  = p_OP_ShowLater->time;
	
	LCD_Show_Bit |= STATUS_BIT_PERCENTAGE;
	Lcd_Show();
}

//-------------  To-->训练模式  num:1-4 ------------------------------------
void To_Train_Mode(uint8_t num)
{
	uint8_t plan=1;
	
	if(Is_Mode_Legal(num) == 0)
		plan = 1;
	else
		plan = num;
	Special_Status_Delete(SPECIAL_BIT_SKIP_INITIAL);
	Set_System_State_Machine(TRAINING_MODE_INITIAL);
	Set_System_State_Mode(plan);
	Special_Status_Delete(SPECIAL_BIT_SKIP_STARTING);
	
	p_OP_ShowLater->time = 0;
	
	Set_OP_ShowNow_Speed( p_OP_PMode[plan-1][0].speed);
	*p_OP_ShowNow_Time = 0;
	
	
	LCD_Show_Bit |= STATUS_BIT_PERCENTAGE;
	Lcd_Show();
}


//-------------  To-->自测 ------------------------------------
void System_Self_Testing_Porgram(void)
{
#ifdef EXTERNAL_EMBED_HOME_SCREEN
	//for(uint8_t i=0; i<2; i++)
	{
		Drive_Control_Board_LED_Set(DRIVE_CONTROL_BOARD_LEN_START);
		osDelay(2000);
		Drive_Control_Board_LED_Set(DRIVE_CONTROL_BOARD_LEN_POWER);
		osDelay(2000);
		Drive_Control_Board_LED_Set(DRIVE_CONTROL_BOARD_LEN_FAULT);
		osDelay(1000);
	}
#else
	Buzzer_Click_Long_On(1);
	Breath_light_Max();
	
	Clean_Comm_Test();//
	mcu_start_wifitest();
	
	Led_Button_On(0);	// 按键
	// 屏幕
	TM1621_BLACK_ON();
	TM1621_Show_All();//全亮 3s
	osDelay(2000);
	TM1621_Show_Repeat_All();//全部循环
	
	Lcd_System_Information();//机型码 & 拨码状态 6s
	osDelay(2000);
#endif
}

void System_Self_Checking_Porgram(void)
{
#ifdef EXTERNAL_EMBED_HOME_SCREEN
	Clean_Comm_Test();//
	//for(uint8_t i=0; i<2; i++)
	{
		Drive_Control_Board_LED_Set(DRIVE_CONTROL_BOARD_LEN_START);
		osDelay(3000);
		Drive_Control_Board_LED_Set(DRIVE_CONTROL_BOARD_LEN_POWER);
		osDelay(3000);
		Drive_Control_Board_LED_Set(DRIVE_CONTROL_BOARD_LEN_FAULT);
		osDelay(3000);
		Drive_Control_Board_LED_Set(DRIVE_CONTROL_BOARD_LEN_ALL);
		osDelay(3000);
	}
#else
	Buzzer_Click_Long_On(1);
	Breath_light_Max();
	
	Clean_Comm_Test();//
	mcu_start_wifitest();
	
	Led_Button_On(0);	// 按键
	// 屏幕
	TM1621_BLACK_ON();
	TM1621_Show_All();//全亮 3s
	osDelay(3000);
	TM1621_Show_Repeat_All();//全部循环
	
	Lcd_System_Information();//机型码 & 拨码状态 6s
	osDelay(6000);
#endif
}

#ifdef FREEROTS_TASK_REQUEST_BACKEND_MONITOR
extern TaskHandle_t Monitor_TaskHandle;
#endif

#ifdef FREEROTS_TASK_REQUEST_MAIN_RS485
extern TaskHandle_t Rs485Main_TaskHandle;
#endif

#ifdef FREEROTS_TASK_REQUEST_MAIN_MODBUS
extern TaskHandle_t MainModbus_TaskHandle;
#endif

#ifdef FREEROTS_TASK_REQUEST_BREATH_LEGHT
extern TaskHandle_t Breath_Light_TaHandle;
#endif

#ifdef FREEROTS_TASK_REQUEST_RS485_MODBUS
extern TaskHandle_t Rs485_Modbus_TaHandle;
#endif

#ifdef FREEROTS_TASK_REQUEST_MAIN
extern TaskHandle_t Main_TaskHandle;
#endif

#ifdef FREEROTS_TASK_REQUEST_KEY
extern TaskHandle_t Key_Button_TaskHandle;
#endif

#ifdef FREEROTS_TASK_REQUEST_MOTOR
extern TaskHandle_t Motor_TaskHandle;
#endif

#ifdef FREEROTS_TASK_REQUEST_WIFI
extern TaskHandle_t wifi_moduleHandle;
#endif

#ifdef FREEROTS_TASK_REQUEST_BT
extern TaskHandle_t BT_TaskHandle;
#endif

#ifdef FREEROTS_TASK_REQUEST_MODBUS_II
extern TaskHandle_t Modbus_II_TaskHandle;
#endif

void Freertos_TaskSuspend_Wifi(void)
{
	// 暂停任务
#ifdef FREEROTS_TASK_REQUEST_BACKEND_MONITOR
	osThreadSuspend(Monitor_TaskHandle);
#endif
	
#ifdef FREEROTS_TASK_REQUEST_MAIN_RS485
	osThreadSuspend(Rs485Main_TaskHandle);
#endif
	
#ifdef FREEROTS_TASK_REQUEST_MAIN_MODBUS
	osThreadSuspend(MainModbus_TaskHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_BREATH_LEGHT
	osThreadSuspend(Breath_Light_TaHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_RS485_MODBUS
	osThreadSuspend(Rs485_Modbus_TaHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_MAIN
	osThreadSuspend(Main_TaskHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_KEY
	osThreadSuspend(Key_Button_TaskHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_MOTOR
	osThreadSuspend(Motor_TaskHandle);
#endif

//#ifdef FREEROTS_TASK_REQUEST_WIFI
	//osThreadSuspend(wifi_moduleHandle);
//#endif

#ifdef FREEROTS_TASK_REQUEST_BT
	osThreadSuspend(BT_TaskHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_MODBUS_II
	osThreadSuspend(Modbus_II_TaskHandle);
#endif

	Disable_Usart_Receiver(MACRO_MODBUS_USART);
	Disable_Usart_Receiver(MACRO_DRIVER_USART);
	Disable_Usart_Receiver(MACRO_BLUETOOTH_USART);
}



void Freertos_TaskSuspend_BT(void)
{
	// 暂停任务
#ifdef FREEROTS_TASK_REQUEST_BACKEND_MONITOR
	osThreadSuspend(Monitor_TaskHandle);
#endif
		
#ifdef FREEROTS_TASK_REQUEST_MAIN_RS485
	osThreadSuspend(Rs485Main_TaskHandle);
#endif
	
#ifdef FREEROTS_TASK_REQUEST_MAIN_MODBUS
	osThreadSuspend(MainModbus_TaskHandle);
#endif
	
#ifdef FREEROTS_TASK_REQUEST_BREATH_LEGHT
	osThreadSuspend(Breath_Light_TaHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_RS485_MODBUS
	osThreadSuspend(Rs485_Modbus_TaHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_MAIN
	osThreadSuspend(Main_TaskHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_KEY
	osThreadSuspend(Key_Button_TaskHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_MOTOR
	osThreadSuspend(Motor_TaskHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_WIFI
	osThreadSuspend(wifi_moduleHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_BT
	//osThreadSuspend(BT_TaskHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_MODBUS_II
	osThreadSuspend(Modbus_II_TaskHandle);
#endif
}

void Freertos_TaskSuspend_RS485(void)
{
	// 暂停任务
	
#ifdef FREEROTS_TASK_REQUEST_BACKEND_MONITOR
	osThreadSuspend(Monitor_TaskHandle);
#endif
	
#ifdef FREEROTS_TASK_REQUEST_MAIN_RS485
	osThreadSuspend(Rs485Main_TaskHandle);
#endif
	
#ifdef FREEROTS_TASK_REQUEST_MAIN_MODBUS
	osThreadSuspend(MainModbus_TaskHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_BREATH_LEGHT
	osThreadSuspend(Breath_Light_TaHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_RS485_MODBUS
	//osThreadSuspend(Rs485_Modbus_TaHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_MAIN
	osThreadSuspend(Main_TaskHandle);
#endif
	
#ifdef FREEROTS_TASK_REQUEST_KEY
	osThreadSuspend(Key_Button_TaskHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_MOTOR
	osThreadSuspend(Motor_TaskHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_WIFI
	osThreadSuspend(wifi_moduleHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_BT
	osThreadSuspend(BT_TaskHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_MODBUS_II
	osThreadSuspend(Modbus_II_TaskHandle);
#endif

	Disable_Usart_Receiver(MACRO_MODBUS_USART);
	Disable_Usart_Receiver(MACRO_DRIVER_USART);
	Disable_Usart_Receiver(MACRO_BLUETOOTH_USART);
}

void Freertos_TaskSuspend_MainModbus(void)
{
	// 暂停任务
	
#ifdef FREEROTS_TASK_REQUEST_BACKEND_MONITOR
	osThreadSuspend(Monitor_TaskHandle);
#endif
	
#ifdef FREEROTS_TASK_REQUEST_MAIN_RS485
	osThreadSuspend(Rs485Main_TaskHandle);
#endif
	
#ifdef FREEROTS_TASK_REQUEST_MAIN_MODBUS
	//osThreadSuspend(MainModbus_TaskHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_BREATH_LEGHT
	osThreadSuspend(Breath_Light_TaHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_RS485_MODBUS
	osThreadSuspend(Rs485_Modbus_TaHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_MAIN
	osThreadSuspend(Main_TaskHandle);
#endif
	
#ifdef FREEROTS_TASK_REQUEST_KEY
	osThreadSuspend(Key_Button_TaskHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_MOTOR
	osThreadSuspend(Motor_TaskHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_WIFI
	osThreadSuspend(wifi_moduleHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_BT
	osThreadSuspend(BT_TaskHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_MODBUS_II
	osThreadSuspend(Modbus_II_TaskHandle);
#endif

	Disable_Usart_Receiver(MACRO_MODBUS_USART);
	Disable_Usart_Receiver(MACRO_DRIVER_USART);
	Disable_Usart_Receiver(MACRO_BLUETOOTH_USART);
}

void Freertos_TaskResume_All(void)
{
	// 恢复任务
	
#ifdef FREEROTS_TASK_REQUEST_BACKEND_MONITOR
	osThreadResume(Monitor_TaskHandle);
#endif
	
#ifdef FREEROTS_TASK_REQUEST_MAIN_RS485
	osThreadResume(Rs485Main_TaskHandle);
#endif
	
#ifdef FREEROTS_TASK_REQUEST_MAIN_MODBUS
	osThreadResume(MainModbus_TaskHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_BREATH_LEGHT
	osThreadResume(Breath_Light_TaHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_RS485_MODBUS
	osThreadResume(Rs485_Modbus_TaHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_MAIN
	osThreadResume(Main_TaskHandle);
#endif
	
#ifdef FREEROTS_TASK_REQUEST_KEY
	osThreadResume(Key_Button_TaskHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_MOTOR
	osThreadResume(Motor_TaskHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_WIFI
	osThreadResume(wifi_moduleHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_BT
	osThreadResume(BT_TaskHandle);
#endif

#ifdef FREEROTS_TASK_REQUEST_MODBUS_II
	osThreadResume(Modbus_II_TaskHandle);
#endif
}


