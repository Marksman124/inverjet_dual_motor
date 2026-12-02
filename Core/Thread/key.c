/**
******************************************************************************
* @file				key.c
* @brief			Key function implementation
*
* @author			WQG
* @versions		v1.0
* @date				2024-6-15
******************************************************************************
*/

/* Includes ------------------------------------------------------------------*/
#include "key.h"
#include "tm1621.h"
#include "data.h"
#include "timing.h"
#include "display.h"
#include "debug_protocol.h"
#include "wifi.h"
#include "down_conversion.h"
#include "operation.h"
/* Private includes ----------------------------------------------------------*/


/* Private typedef -----------------------------------------------------------*/


/* Private define ------------------------------------------------------------*/


/* Private macro -------------------------------------------------------------*/

#define KEY_IO_NUMBER_MAX			7		//wuqingguang

//------------------- led & 引脚 ----------------------------
#define LED_SPEED_IO_PORT			GPIOC
#define LED_SPEED_IO_PIN			GPIO_PIN_3

#define LED_TIME_IO_PORT			GPIOC
#define LED_TIME_IO_PIN				GPIO_PIN_2

#define LED_TRAIN_IO_PORT			GPIOC
#define LED_TRAIN_IO_PIN			GPIO_PIN_1

#define LED_POWER_IO_PORT			GPIOC//GPIOA
#define LED_POWER_IO_PIN			GPIO_PIN_0//GPIO_PIN_1

/* Private variables ---------------------------------------------------------*/

// 按键对应 引脚    //wuqingguang
IO_Hardware_Pin Key_Gpio_Pin_Array[KEY_IO_NUMBER_MAX] = {
	{ Key_Speed_GPIO_Port, 	Key_Speed_Pin }, 
	{ Key_Time_GPIO_Port, 	Key_Time_Pin }, 
	{ Key_Mode_GPIO_Port, 	Key_Mode_Pin }, 
	{ Key_Power_GPIO_Port, 	Key_Power_Pin }, 
	{ DI_Key_Power_GPIO_Port, DI_Key_Power_Pin },
	{ DI_Key_Up_GPIO_Port, 		DI_Key_Up_Pin },
	{ DI_Key_Down_GPIO_Port, 	DI_Key_Down_Pin }
};

// 按键灯对应 引脚
uint8_t Key_IO_Ordering_Value[KEY_CALL_OUT_NUMBER_MAX]={
	KEY_VALUE_BIT_BUTTON_1,
	KEY_VALUE_BIT_BUTTON_2,
	KEY_VALUE_BIT_BUTTON_3,
	KEY_VALUE_BIT_BUTTON_4,
	KEY_VALUE_BIT_BUTTON_1|KEY_VALUE_BIT_BUTTON_2,
	KEY_VALUE_BIT_BUTTON_1|KEY_VALUE_BIT_BUTTON_3,
	KEY_VALUE_BIT_BUTTON_2|KEY_VALUE_BIT_BUTTON_3,
	KEY_VALUE_BIT_BUTTON_2|KEY_VALUE_BIT_BUTTON_4,
	KEY_VALUE_BIT_BUTTON_5,
	KEY_VALUE_BIT_BUTTON_6,
	KEY_VALUE_BIT_BUTTON_7,
};

#ifdef CM_GERMANY_ONE_EXTERNAL_PNEUMATIC_BUTTON
// 短按 槽函数
void (*p_Funtion_Button[KEY_CALL_OUT_NUMBER_MAX])(void) = {
	on_pushButton_clicked,  on_pushButton_2_clicked,  on_pushButton_3_clicked,  on_pushButton_4_Short_Press,
	on_pushButton_1_2_Short_Press, on_pushButton_1_3_Short_Press, 
	on_pushButton_2_3_Short_Press, on_pushButton_2_4_Short_Press,
	on_pushButton_NULL_Press,
	on_DiButton_Add_clicked,
	on_pushButton_NULL_Press,
};

// 长按 槽函数
void (*p_Funtion_Long_Press[KEY_CALL_OUT_NUMBER_MAX])(void) = {
	on_pushButton_1_Long_Press,  on_pushButton_2_Long_Press,  on_pushButton_3_Long_Press,  on_pushButton_4_Long_Press,
	on_pushButton_1_2_Long_Press, on_pushButton_1_3_Long_Press,
	on_pushButton_2_3_Long_Press, on_pushButton_2_4_Long_Press,
	on_pushButton_NULL_Press,
	on_pushButton_4_Long_Press,  
	on_pushButton_NULL_Press,
};
#else
	#if IS_EMBED_SYSTEM_TYPE(SYSTEM_PRODUCT_PROJECT_NAME)
	// 短按 槽函数
	void (*p_Funtion_Button[KEY_CALL_OUT_NUMBER_MAX])(void) = {
		on_pushButton_clicked,  on_pushButton_2_clicked,  on_pushButton_3_clicked,  on_pushButton_4_Short_Press,
		on_pushButton_1_2_Short_Press, on_pushButton_1_3_Short_Press, 
		on_pushButton_2_3_Short_Press, on_pushButton_2_4_Short_Press,
		on_pushButton_4_Long_Press,
		on_DiButton_Speed_clicked,
		on_pushButton_NULL_Press,
	};
	#else
	// 短按 槽函数
	void (*p_Funtion_Button[KEY_CALL_OUT_NUMBER_MAX])(void) = {
		on_pushButton_clicked,  on_pushButton_2_clicked,  on_pushButton_3_clicked,  on_pushButton_4_Short_Press,
		on_pushButton_1_2_Short_Press, on_pushButton_1_3_Short_Press, 
		on_pushButton_2_3_Short_Press, on_pushButton_2_4_Short_Press,
		on_pushButton_4_Long_Press,
		on_DiButton_Add_clicked,
		on_DiButton_Minus_clicked,
	};
	#endif
	// 长按 槽函数
	void (*p_Funtion_Long_Press[KEY_CALL_OUT_NUMBER_MAX])(void) = {
		on_pushButton_1_Long_Press,  on_pushButton_2_Long_Press,  on_pushButton_3_Long_Press,  on_pushButton_4_Long_Press,
		on_pushButton_1_2_Long_Press, on_pushButton_1_3_Long_Press,
		on_pushButton_2_3_Long_Press, on_pushButton_2_4_Long_Press,
		on_pushButton_NULL_Press,
		on_pushButton_NULL_Press,  
		on_pushButton_NULL_Press,
	};

#endif
// 各槽 长按判断 时长
uint32_t Key_Long_Press_Confirm_Value[KEY_CALL_OUT_NUMBER_MAX]={
	KEY_LONG_PRESS_TIME_1S, KEY_LONG_PRESS_TIME_2S, KEY_LONG_PRESS_TIME_2S, KEY_LONG_PRESS_TIME_2S,
	KEY_LONG_PRESS_TIME_2S, KEY_LONG_PRESS_TIME_2S,KEY_LONG_PRESS_TIME_2S,KEY_LONG_PRESS_TIME_2S,
	KEY_LONG_PRESS_TIME_2S,KEY_LONG_PRESS_TIME_2S,KEY_LONG_PRESS_TIME_2S,
};



//------------------- 变量 声明 ----------------------------
uint8_t Key_IO_Hardware = 0;		// 读取key 值
uint8_t Key_IO_Old = 0;					// 上一次 key 值


uint8_t Key_Multiple_Clicks_cnt = 0;				//8 次连击计数
uint8_t Key_Multiple_Clicks_Old = 0;		// 上一次 key 值
uint32_t Key_Multiple_Clicks_time = 0;		// 第一次 key 时间
uint32_t Key_Handler_Timer=0;

uint32_t Key_For_Sleep_time = 0;		// 睡眠时间

uint32_t Key_Long_Press_cnt[KEY_CALL_OUT_NUMBER_MAX]={0};	// 长按 计数器

uint8_t System_Self_Testing_State;

/* Private function prototypes -----------------------------------------------*/


/* Private user code ---------------------------------------------------------*/
/**********************************************************************************************
*
*						按键回调    短按
*
**********************************************************************************************/
//================================== ① 档位键
void on_pushButton_clicked(void)
{
	if((System_is_Power_Off()) || System_is_Pause() || System_is_Stop() ||  System_Mode_Surf())
			return;
	Buzzer_Click_On();
	if(Special_Status_Get(SPECIAL_BIT_SPEED_100_GEAR))
	{
		/*if(Get_Temp_Slow_Down_State())
		{
			//Clean_Temp_Slow_Down_Timer();
			if(*p_OP_ShowNow_Speed >= Get_Down_Conversion_Speed_Now())
				*p_OP_ShowNow_Speed = MOTOR_PERCENT_SPEED_MIX;
			else
				*p_OP_ShowNow_Speed += KEY_SPEED_INCREASE_100_GEAR;
		}
		else*/
		{
			if(*p_OP_ShowNow_Speed >= MOTOR_PERCENT_SPEED_MAX)
				*p_OP_ShowNow_Speed = MOTOR_PERCENT_SPEED_MIX;
			else
				*p_OP_ShowNow_Speed += KEY_SPEED_INCREASE_100_GEAR;
		}
		if(Motor_is_Start())
		{
			Special_Status_Add(SPECIAL_BIT_SPEED_CHANGE);
			Clean_Change_Speed_Timer();
		}
		else
			Arbitrarily_To_Initial();
		
		Update_OP_Speed();
		//Lcd_Show();
	}
	else
	{
/*		if(Get_Temp_Slow_Down_State())
		{
			//Clean_Temp_Slow_Down_Timer();
			if((*p_OP_ShowNow_Speed + KEY_SPEED_INCREASE_20_GEAR) >= Get_Down_Conversion_Speed_Now())
				*p_OP_ShowNow_Speed = MOTOR_PERCENT_SPEED_MIX;
			else
				*p_OP_ShowNow_Speed += KEY_SPEED_INCREASE_20_GEAR;
		}
		else*/
		{
			if((*p_OP_ShowNow_Speed % MOTOR_PERCENT_SPEED_MIX) != 0)
				*p_OP_ShowNow_Speed += (MOTOR_PERCENT_SPEED_MIX-(*p_OP_ShowNow_Speed % MOTOR_PERCENT_SPEED_MIX));
			else
				*p_OP_ShowNow_Speed += KEY_SPEED_INCREASE_20_GEAR;
			
			if(*p_OP_ShowNow_Speed > MOTOR_PERCENT_SPEED_MAX)
				*p_OP_ShowNow_Speed = MOTOR_PERCENT_SPEED_MIX;
		}
		if(Motor_is_Start())
		{
			Special_Status_Add(SPECIAL_BIT_SPEED_CHANGE);
			Clean_Change_Speed_Timer();
		}
		else
			Arbitrarily_To_Initial();
		
		Update_OP_Speed();
		//Lcd_Show();
	}
}

//================================== ② 时间键
void on_pushButton_2_clicked(void)
{
	if(System_is_Power_Off())
		return;
	Buzzer_Click_On();
	//Clean_Swimming_Distance();//清除计算距离
	Clean_Timing_Timer_Cnt();
	
	if(Get_System_State_Machine() == TIMING_MODE_INITIAL)
	{
			if(*p_OP_ShowNow_Time >= MOTOR_TIME_GEAR_MAX)
					*p_OP_ShowNow_Time = MOTOR_TIME_GEAR_MIX;
			else
			{
					if((*p_OP_ShowNow_Time % MOTOR_TIME_GEAR_OFFSET) != 0)
							*p_OP_ShowNow_Time += (MOTOR_TIME_GEAR_OFFSET-(*p_OP_ShowNow_Time % MOTOR_TIME_GEAR_OFFSET));
					else
							*p_OP_ShowNow_Time += MOTOR_TIME_GEAR_OFFSET;
			}
			
			Update_OP_Time();
			//Lcd_Show();
	}
	else
	{
			To_Timing_Mode();
	}
	Arbitrarily_To_Initial();
	
//	if(Get_System_State_Machine() <= TIMING_MODE_STOP)	// 定时
//	{
//		p_OP_Timing_Mode->time = *p_OP_ShowNow_Time;
//	}
}

//================================== ③ 模式键
void on_pushButton_3_clicked(void)
{
	if(System_is_Power_Off())
		return;
	Buzzer_Click_On();
	//Clean_Swimming_Distance();//清除计算距离
		
	if(System_Mode_Free())
	{
			To_Train_Mode(1);
	}
	else if(System_Mode_Train())
	{
			if(Get_System_State_Mode() >= SURFING_MODE_NUMBER_ID)
			{
					To_Free_Mode(FREE_MODE_AUTO_START);
			}
			else
			{
					To_Train_Mode((Get_System_State_Mode()+1));
			}
	}
	else
	{
			To_Free_Mode(FREE_MODE_AUTO_START);
	}
}

//================================== ④ 开机键  短按
void on_pushButton_4_Short_Press(void)
{
	if(System_is_Power_Off())//关机中 执行开机
	{
			return;
	}
	Buzzer_Click_On();

	if(System_is_Initial() && (Special_Status_Get(SPECIAL_BIT_SKIP_INITIAL)))	// 初始 --> 立即启动
	{
			Special_Status_Delete(SPECIAL_BIT_SKIP_INITIAL);
			Arbitrarily_To_Running();
			Data_Set_Current_Speed(p_OP_ShowLater->speed);//注意,需要在切完运行状态后再设置速度,如"启动"
	}
	else if(System_is_Pause())	// 暂停 --> 启动
	{
		Arbitrarily_To_Running();
		Data_Set_Current_Speed(p_OP_ShowLater->speed);//注意,需要在切完运行状态后再设置速度,如"启动"
	}
	else if(System_is_Stop())	// 结束 --> 自由模式初始
	{
		Jump_After_Stop();
	}
	else	// 其它 --> 暂停
	{
		if((*p_OP_ShowNow_Speed == 0)&&(p_OP_ShowLater->speed > 0))
		{
			DEBUG_PRINT("\n\n\np_OP_ShowNow_Speed 错误 p_OP_ShowLater->speed = %d\n",p_OP_ShowLater->speed);
		}
		else
		{
			p_OP_ShowLater->speed = *p_OP_ShowNow_Speed;
			*p_OP_ShowNow_Speed = 0;
			Data_Set_Current_Speed(0);//注意,需要在切完运行状态后再设置速度,如"启动"
		}
		Arbitrarily_To_Pause();
	}
	
	//*p_OP_ShowNow_Time = 20;
	//Lcd_Show();
}

//================================== ① + ②  组合键  测试 设置故障
void on_pushButton_1_2_Short_Press(void)
{
	//Set_Fault_Data(0xAC);
}

//================================== ① + ③  组合键  短按   切换档位 100级 or 5级
void on_pushButton_1_3_Short_Press(void)
{
//	if(System_is_Power_Off())
//		return;
//	
//	if(Special_Status_Get(SPECIAL_BIT_SPEED_100_GEAR))
//		Special_Status_Delete(SPECIAL_BIT_SPEED_100_GEAR);
//	else
//		Special_Status_Add(SPECIAL_BIT_SPEED_100_GEAR);
}

//================================== ② + ③  组合键  恢复出厂设置
void on_pushButton_2_3_Short_Press(void)
{
	//Restore_Factory_Settings();
}

//================================== ② + ④  组合键  进入操作菜单
void on_pushButton_2_4_Short_Press(void)
{
	//To_Operation_Menu();
}

/**********************************************************************************************
*
*						按键回调    短按  拓展键
*
**********************************************************************************************/
#ifdef CM_GERMANY_ONE_EXTERNAL_PNEUMATIC_BUTTON
//==================================  +  键  非标
void on_DiButton_Add_clicked(void)
{
	if((System_is_Power_Off()) || System_is_Pause() || System_is_Stop() ||  System_Mode_Surf())
			return;

	if((*p_OP_ShowNow_Speed % MOTOR_PERCENT_SPEED_MIX) != 0)
		*p_OP_ShowNow_Speed += (MOTOR_PERCENT_SPEED_MIX-(*p_OP_ShowNow_Speed % MOTOR_PERCENT_SPEED_MIX));
	else
		*p_OP_ShowNow_Speed += KEY_SPEED_INCREASE_20_GEAR;
	
	if(*p_OP_ShowNow_Speed > MOTOR_PERCENT_SPEED_MAX)
		*p_OP_ShowNow_Speed = MOTOR_PERCENT_SPEED_MIX;
		
	if(Motor_is_Start())
	{
		Special_Status_Add(SPECIAL_BIT_SPEED_CHANGE);
		Clean_Change_Speed_Timer();
	}
	else
		Arbitrarily_To_Initial();
	
	Update_OP_Speed();
}
#else
//==================================  +  键
void on_DiButton_Add_clicked(void)
{
	if((System_is_Power_Off()) || System_is_Pause() || System_is_Stop() ||  System_Mode_Surf())
			return;
	Buzzer_Click_On();
	
	if(*p_OP_ShowNow_Speed < MOTOR_PERCENT_SPEED_MAX)
	{	
		if((*p_OP_ShowNow_Speed % MOTOR_PERCENT_SPEED_MIX) != 0)
			*p_OP_ShowNow_Speed += (MOTOR_PERCENT_SPEED_MIX-(*p_OP_ShowNow_Speed % MOTOR_PERCENT_SPEED_MIX));
		else
			*p_OP_ShowNow_Speed += KEY_SPEED_INCREASE_20_GEAR;
	}
	else
		*p_OP_ShowNow_Speed = MOTOR_PERCENT_SPEED_MAX;
	
	if(Motor_is_Start())
	{
		Special_Status_Add(SPECIAL_BIT_SPEED_CHANGE);
		Clean_Change_Speed_Timer();
	}
	else
		Arbitrarily_To_Initial();
	
	Update_OP_Speed();
}
#endif

//==================================   - 键
void on_DiButton_Minus_clicked(void)
{
	if((System_is_Power_Off()) || System_is_Pause() || System_is_Stop() ||  System_Mode_Surf())
			return;
	Buzzer_Click_On();
	
	if(*p_OP_ShowNow_Speed > MOTOR_PERCENT_SPEED_MIX)
	{
		if((*p_OP_ShowNow_Speed % MOTOR_PERCENT_SPEED_MIX) != 0)
			*p_OP_ShowNow_Speed -= (MOTOR_PERCENT_SPEED_MIX-(*p_OP_ShowNow_Speed % MOTOR_PERCENT_SPEED_MIX));
		else
			*p_OP_ShowNow_Speed -= KEY_SPEED_INCREASE_20_GEAR;
	}
	else
		*p_OP_ShowNow_Speed = MOTOR_PERCENT_SPEED_MIX;
	
	if(Motor_is_Start())
	{
		Special_Status_Add(SPECIAL_BIT_SPEED_CHANGE);
		Clean_Change_Speed_Timer();
	}
	else
		Arbitrarily_To_Initial();
	
	Update_OP_Speed();
}

//==================================  外部  档键
void on_DiButton_Speed_clicked(void)
{
	if(System_is_Power_Off() || System_is_Stop() ||  System_Mode_Surf())
			return;
	Buzzer_Click_On();

	if(System_is_Pause())	// 暂停 --> 启动
	{
		Arbitrarily_To_Running();
		Data_Set_Current_Speed(p_OP_ShowLater->speed);//注意,需要在切完运行状态后再设置速度,如"启动"
	}
	else
	{
		if((*p_OP_ShowNow_Speed % MOTOR_PERCENT_SPEED_MIX) != 0)
			*p_OP_ShowNow_Speed += (MOTOR_PERCENT_SPEED_MIX-(*p_OP_ShowNow_Speed % MOTOR_PERCENT_SPEED_MIX));
		else
			*p_OP_ShowNow_Speed += KEY_SPEED_INCREASE_20_GEAR;
		
		if(*p_OP_ShowNow_Speed > MOTOR_PERCENT_SPEED_MAX)
			*p_OP_ShowNow_Speed = MOTOR_PERCENT_SPEED_MIX;
			
		if(Motor_is_Start())
		{
			Special_Status_Add(SPECIAL_BIT_SPEED_CHANGE);
			Clean_Change_Speed_Timer();
		}
		else
			Arbitrarily_To_Initial();
		Update_OP_Speed();
	}
}

/**********************************************************************************************
*
*						按键回调    长按
*
**********************************************************************************************/
//================================== ① 档位键
void on_pushButton_1_Long_Press(void)
{
	static uint8_t pushButton_1_delay_cnt = 0;
	//刷太快了  20ms
	if(pushButton_1_delay_cnt++ < KEY_LONG_PRESS_STEP)
		return;
	pushButton_1_delay_cnt = 0;
	
	if((System_is_Power_Off()) || System_is_Pause() || System_is_Stop() ||  System_Mode_Surf())
			return;
//	if(Key_Long_Press_cnt[0] == KEY_LONG_PRESS_TIME_2S)
//	{
//		//长按可设 高精度转速
//		if(Special_Status_Get(SPECIAL_BIT_SPEED_100_GEAR) == 0)
//			Special_Status_Add(SPECIAL_BIT_SPEED_100_GEAR);
//	}
	
	if(Special_Status_Get(SPECIAL_BIT_SPEED_100_GEAR))
	{
		if(*p_OP_ShowNow_Speed >= MOTOR_PERCENT_SPEED_MAX)
			*p_OP_ShowNow_Speed = MOTOR_PERCENT_SPEED_MIX;
		else
			*p_OP_ShowNow_Speed += KEY_SPEED_INCREASE_100_GEAR;
		
		if(Motor_is_Start())
		{
			Special_Status_Add(SPECIAL_BIT_SPEED_CHANGE);
			Clean_Change_Speed_Timer();
		}
		else
			Arbitrarily_To_Initial();
		
		Update_OP_Speed();
		//Lcd_Show();
	}
	/*{
		if(*p_OP_ShowNow_Speed >= MOTOR_PERCENT_SPEED_MAX)
			*p_OP_ShowNow_Speed = MOTOR_PERCENT_SPEED_MIX;
		else
			*p_OP_ShowNow_Speed += KEY_SPEED_INCREASE_100_GEAR;

		Arbitrarily_To_Initial();
		//Lcd_Show();
		Update_OP_Speed();
	}*/

}
//================================== ② 时间键
void on_pushButton_2_Long_Press(void)
{
	//IN_CHECK_ERROR_MODE();//wuqingguang
}
//================================== ③ 模式键
void on_pushButton_3_Long_Press(void)
{

}
//================================== ④ 开机键  短按
void on_pushButton_4_Long_Press(void)
{
	Buzzer_Click_Long_On(1);
	
	if(System_is_Power_Off())//关机中 执行开机
	{
			System_Power_On();
	}
	else
	{
    System_Power_Off();
	}
	
	//Key_Long_Press_cnt[3] = 0;
	
}
//================================== 空键
void on_pushButton_NULL_Press(void)
{
}
//================================== ① + ②  组合键
//   wifi配对
void on_pushButton_1_2_Long_Press(void)
{
	if(System_is_Power_Off())
		return;
	
		Buzzer_Click_Long_On(1);
	WIFI_Get_In_Distribution();
}

//================================== ① + ③  组合键
void on_pushButton_1_3_Long_Press(void)
{
	if(System_is_Power_Off())
		return;
	
	Buzzer_Click_Long_On(1);
	
	if(Special_Status_Get(SPECIAL_BIT_SPEED_100_GEAR))
		Special_Status_Delete(SPECIAL_BIT_SPEED_100_GEAR);
	else
		Special_Status_Add(SPECIAL_BIT_SPEED_100_GEAR);
	
}
//================================== ② + ③  组合键
//   蓝牙配对
void on_pushButton_2_3_Long_Press(void)
{
	if(System_is_Power_Off())
		return;

		Buzzer_Click_Long_On(1);
	BT_Get_In_Distribution();
	
}
//================================== ② + ④  组合键
//  关机下   恢复出厂
void on_pushButton_2_4_Long_Press(void)
{
//	if(System_is_Power_Off())
//	{
//		Restore_Factory_Settings();
//	}
}

//***************************************************************************************************


//------------------- 硬件 & 驱动 ----------------------------
// 初始化
void App_Key_Init(void)
{
	Led_Button_On(0x0F);	// 按键
	
//	System_Boot_Screens();
//	System_Power_Off();
	
}

//------------------- 按键灯 ----------------------------
// 按键灯
void Led_Button_On(uint8_t para)
{
	//return;
#ifndef EXTERNAL_EMBED_HOME_SCREEN					// 电箱 转接板

	if(para & 1<<0)
		HAL_GPIO_WritePin(LED_SPEED_IO_PORT, LED_SPEED_IO_PIN, GPIO_PIN_SET);		// 1
	else
		HAL_GPIO_WritePin(LED_SPEED_IO_PORT, LED_SPEED_IO_PIN, GPIO_PIN_RESET);	// 0	
	
	if(para & 1<<1)
		HAL_GPIO_WritePin(LED_TIME_IO_PORT, LED_TIME_IO_PIN, GPIO_PIN_SET);		// 1
	else
		HAL_GPIO_WritePin(LED_TIME_IO_PORT, LED_TIME_IO_PIN, GPIO_PIN_RESET);	// 0	
	
	if(para & 1<<2)
		HAL_GPIO_WritePin(LED_TRAIN_IO_PORT, LED_TRAIN_IO_PIN, GPIO_PIN_SET);		// 1
	else
		HAL_GPIO_WritePin(LED_TRAIN_IO_PORT, LED_TRAIN_IO_PIN, GPIO_PIN_RESET);	// 0	
	
	if(para & 1<<3)
		HAL_GPIO_WritePin(LED_POWER_IO_PORT, LED_POWER_IO_PIN, GPIO_PIN_SET);		// 1
	else
		HAL_GPIO_WritePin(LED_POWER_IO_PORT, LED_POWER_IO_PIN, GPIO_PIN_RESET);	// 0
		
#endif
}
// 调试
void Led_Debug_On(uint8_t para, uint8_t vaule)
{
	//GPIO_PinState PinState;

	return;
	/*if(vaule == 0)
		PinState = GPIO_PIN_RESET;
	else
		PinState = GPIO_PIN_SET;
	
	if(para == 1)
		HAL_GPIO_WritePin(Debug_Led_01_GPIO_Port, Debug_Led_01_Pin, PinState);
	else if(para == 2)
		HAL_GPIO_WritePin(Debug_Led_02_GPIO_Port, Debug_Led_02_Pin, PinState);
	else if(para == 3)
		HAL_GPIO_WritePin(LED_SPEED_IO_PORT, LED_SPEED_IO_PIN, PinState);
	else if(para == 4)
		HAL_GPIO_WritePin(LED_TIME_IO_PORT, LED_TIME_IO_PIN, PinState);
	else if(para == 5)
		HAL_GPIO_WritePin(LED_TRAIN_IO_PORT, LED_TRAIN_IO_PIN, PinState);
 else if(para == 6)
		HAL_GPIO_WritePin(LED_POWER_IO_PORT, LED_POWER_IO_PIN, PinState);
	*/
}
/**********************************************************************************************
*
*						特殊按键规则
*
**********************************************************************************************/
void Special_Button_Rules(uint8_t key_value)
{
	if(Get_Upgradation_Static() == UPDATE_START_CMD)
		return;
	
	//关机下 计数 8次
	if( Key_Multiple_Clicks_Old != key_value)
	{
		Key_Multiple_Clicks_cnt = 1;
		Key_Multiple_Clicks_Old = key_value;
		Key_Multiple_Clicks_time =  Key_Handler_Timer;
	}

	if( ( Key_Handler_Timer - Key_Multiple_Clicks_time ) <= (KEY_MULTIPLE_CLICKS_TIME/KEY_THREAD_LIFECYCLE))
	{
		if(Key_Multiple_Clicks_cnt >= KEY_MULTIPLE_CLICKS_MAX)
		{
			// 自测
			if(key_value == KEY_VALUE_BIT_BUTTON_1)
			{
				IN_SELF_TEST_MODE();
			}
			// 菜单
			else if(key_value == KEY_VALUE_BIT_BUTTON_2)
			{
				Buzzer_Click_Long_On(1);
				To_Operation_Menu();
				osDelay(1000);
			}
			// 恢复出厂
			else if(key_value == KEY_VALUE_BIT_BUTTON_3)
			{
				Buzzer_Click_Long_On(1);
				Restore_Factory_Settings();
			}
		}
	}
	else
	{
		Key_Multiple_Clicks_cnt = 1;
		Key_Multiple_Clicks_time =  Key_Handler_Timer;
	}
	
	Key_Multiple_Clicks_cnt ++;
}

// 命令控制 按键
void Key_Task_For_Cmd(uint16_t vault)
{
	uint8_t i;
	uint8_t key_vault=0;
	uint8_t key_time=0;
	
	key_vault = (vault & 0xFF);
	key_time = (vault>>8);
	
	if(key_vault == 0)
		return;
	
	for(i=0; i<KEY_CALL_OUT_NUMBER_MAX; i++)
	{
		if(key_vault == Key_IO_Ordering_Value[i])
		{
			Buzzer_Click_On();
			if(key_time >= 2)
			{
				if(System_is_Operation())
					p_Operation_Long_Press[i]();
				else if(System_is_Error())
					p_Fault_Long_Press[i]();
				else
					p_Funtion_Long_Press[i]();
			}
			else
			{
				if(System_is_Operation())
					p_Operation_Button[i]();
				else if(System_is_Error())
					p_Fault_Button[i]();
				else
					p_Funtion_Button[i]();
			}
		}
	}
}

// 按键主循环任务
//  20 ms
void App_Key_Task(System_Ctrl_Mode_Type_enum type)
{
	static uint8_t Long_key_on=0;
	
	uint8_t i;
	uint8_t key_value_now = 0;
	Key_Handler_Timer ++;
	//static uint16_t key_times_cnt[CALL_OUT_NUMBER_MAX] = {0};
		
	if(System_PowerUp_Finish == 0)
		return;
	
		//进入睡眠
		if(Key_Handler_Timer > (Key_For_Sleep_time + KEY_FOR_SLEEP_TIME_SHORT))
		{
			TM1621_Set_light_Mode(1);
		}
		
		for(i=0; i<KEY_CALL_OUT_NUMBER_MAX; i++)
		{
			//if(Key_IO_Hardware == Key_IO_Ordering_Value[i])	
			if((Key_IO_Hardware & Key_IO_Ordering_Value[i])== Key_IO_Ordering_Value[i])
			{
				*p_No_Operation_Second_Cnt = 0;
				Key_For_Sleep_time = Key_Handler_Timer;// 睡眠计时
				TM1621_Set_light_Mode(0);
				
				if(Key_Long_Press_cnt[i] < 0xFFFF)
					Key_Long_Press_cnt[i]++;
				
				if(Key_Long_Press_cnt[i] == KEY_LONG_PRESS_TIME_2S)//长按
				{
#ifdef EXTERNAL_EMBED_HOME_SCREEN				
					Set_DataAddr_Value( MB_FUNC_READ_HOLDING_REGISTER,  MB_ANALOG_KEY_VALUE,  	0x03<< 8 | Key_IO_Hardware);
#else
					if(Key_IO_Hardware == KEY_VALUE_BIT_BUTTON_1)
					{
						if((System_is_Working()&&Special_Status_Get(SPECIAL_BIT_SPEED_100_GEAR)) || System_is_Operation())
						{
							if(Long_key_on == 0)
							{
								Buzzer_Click_Long_On(1);
								Long_key_on = 1;
							}
							Key_Long_Press_cnt[i] --;
						}
					}
					else if(Key_IO_Hardware == KEY_VALUE_BIT_BUTTON_2)
					{
						if(System_is_Operation())
						{
							if(Long_key_on == 0)
							{
								Buzzer_Click_Long_On(1);
								Long_key_on = 1;
							}
							Key_Long_Press_cnt[i] --;
						}
					}
					
					if(System_is_Operation())
						p_Operation_Long_Press[i]();
					else if(System_is_Error())
						p_Fault_Long_Press[i]();
					else
						p_Funtion_Long_Press[i]();
#endif
				}
			}
			else
			{
				key_value_now = (Key_IO_Old & ~Key_IO_Hardware);
				if(key_value_now == Key_IO_Ordering_Value[i])
				{
					if(Key_Long_Press_cnt[i] >= KEY_SHORT_PRESS_TIME)//已经按下
					{
						if((key_value_now == KEY_VALUE_BIT_BUTTON_1)||(key_value_now == KEY_VALUE_BIT_BUTTON_2))
						{
							if(Long_key_on == 1)
							{
								Long_key_on = 0;
								Key_Long_Press_cnt[i] = 0;
								Key_IO_Old = Key_IO_Hardware;
								return ;
							}
						}
						if(Key_Long_Press_cnt[i] >= KEY_LONG_PRESS_TIME_2S)//
						{
							/*if(System_is_Operation())
								p_Operation_Long_Press[i]();
							else if(System_is_Error())
								p_Fault_Long_Press[i]();
							else
								p_Funtion_Long_Press[i]();*/
						}
						else
						{
#ifdef EXTERNAL_EMBED_HOME_SCREEN		
							Set_DataAddr_Value( MB_FUNC_READ_HOLDING_REGISTER,  MB_ANALOG_KEY_VALUE,  	key_value_now);
#else
							//Buzzer_Click_On();
							//测试发送串口
							DEBUG_PRINT("[按键点击]: %d\n",i);
							//测试用 计数
							//Set_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER,MB_ANALOG_KEY_VALUE+1+i,key_times_cnt[i] ++);
							
							if(System_is_Operation())
								p_Operation_Button[i]();
							else if(System_is_Error())
								p_Fault_Button[i]();
							else
							{
								p_Funtion_Button[i]();
								Set_Ctrl_Mode_Type(type);//标记控制来源
							}
							
							//关机下 计数 8次
							if(System_is_Power_Off())
							{
								Special_Button_Rules(Key_IO_Ordering_Value[i]);
							}
#endif
							Key_Long_Press_cnt[i] = 0;
						}
					}
					else
					{
						Key_Long_Press_cnt[i] = 0;
					}
				}
				else
					Key_Long_Press_cnt[i] = 0;
			}
		}
		
		Key_IO_Old = Key_IO_Hardware;
}

// 按键主循环任务
//  20 ms
void App_Key_Handler(void)
{
	static uint8_t io_shake=0;
	static uint8_t io_shake_cnt=0;
	static System_Ctrl_Mode_Type_enum ctrl_from_type = CTRL_FROM_KEY;
	uint8_t i;
	
	Thread_Activity_Sign_Set(THREAD_ACTIVITY_KEY_BUTTON);
	
	if(IS_AUTO_RUNNING_MODE())
		return;
	
	if(*p_Analog_key_Value > 0)
	{
		if((*p_Analog_key_Value>>8) >= 2)
		{
			//长按
			Key_IO_Hardware = (*p_Analog_key_Value & 0xFF);
			for(i=0; i<KEY_CALL_OUT_NUMBER_MAX; i++)
			{
				if(Key_IO_Hardware == Key_IO_Ordering_Value[i])
				{
					Key_Long_Press_cnt[i] = KEY_LONG_PRESS_TIME_2S-1;
				}
			}
		}
		else
		{
			Key_IO_Hardware = *p_Analog_key_Value;
			for(i=0; i<KEY_CALL_OUT_NUMBER_MAX; i++)
			{
				if(Key_IO_Hardware == Key_IO_Ordering_Value[i])
				{
					Key_Long_Press_cnt[i] = KEY_SHORT_PRESS_TIME-1;
				}
			}
		}
		ctrl_from_type = CTRL_FROM_BT;
		App_Key_Task(ctrl_from_type);
		*p_Analog_key_Value = 0;
	}
	/*{
		// 命令控制 按键
		Key_Task_For_Cmd(*p_Analog_key_Value);
		*p_Analog_key_Value = 0;
	}*/
	else
	{
		io_shake = Key_Get_IO_Input();
		if(io_shake > 0)
		{
			ctrl_from_type = CTRL_FROM_KEY;
		}
		if(Key_IO_Hardware == io_shake)
		{
			if(++io_shake_cnt >= KEY_VALUE_SHAKE_TIME)
			{
				//自测模式
				if(IS_SELF_TEST_MODE())
				{
					if(Key_IO_Hardware > 0)
					{
						Buzzer_Click_Long_On(1);
						
						Key_IO_Old |= Key_IO_Hardware;
						Led_Button_On(Key_IO_Old);	// 按键
						Set_DataAddr_Value(MB_FUNC_READ_HOLDING_REGISTER, MB_COMM_TEST_KEY, Key_IO_Old);
					}
				}
				else//正常使用
				{
					App_Key_Task(ctrl_from_type);
				}
			}
		}
		else
		{
			Key_IO_Hardware = io_shake;
			io_shake_cnt = 0;
		}
	}
	
}


// 获取按键
uint8_t Key_Get_IO_Input(void)
{
	uint8_t result=0;
	GPIO_PinState read_io;
	uint8_t i;
	
	for(i=0; i<KEY_IO_NUMBER_MAX; i++) // KEY_IO_NUMBER_MAX
	{
		read_io = HAL_GPIO_ReadPin(Key_Gpio_Pin_Array[i].port, Key_Gpio_Pin_Array[i].pin);
		
		if(read_io == 0)
			result |= (1<<i);
	}
	
	//result &= 0x0F; //屏蔽外接按键
	
	return result;
}


//------------------- 功能接口 ----------------------------

//	开机 进入自由模式
void System_Power_On(void)
{
	Out_Of_Upgradation();
	Freertos_TaskResume_All();
	// 检查各模式 属性
	if(Check_Data_Init())
	{
		Write_MbBuffer_Now();
	}
#if IS_EMBED_SYSTEM_TYPE(SYSTEM_PRODUCT_PROJECT_NAME)
	//	状态
	if(*p_System_Fault_Static > 0)
	//if(If_Fault_Recovery_Max())
		To_Fault_Menu(1);
	else
#endif
		To_Free_Mode(FREE_MODE_AUTO_START);			// ui
	
	Led_Button_On(0x0F);	// 按键
	
	//System_Check_Timer_Update();
	// 后台定时器
	//BlackGround_Task_On();
}

//	关机
void System_Power_Off(void)
{
	char show_mapping[9] = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};
	
#if IS_EMBED_SYSTEM_TYPE(SYSTEM_PRODUCT_PROJECT_NAME)
	//Clean_Swimming_Distance();//清除计算距离
	//清除故障状态
	Timing_Clean_Fault_WithoutCheck();
	//清除降频状态
	Clean_All_Down_Conversion_Status();
	//清除计数器
	Clean_Fault_Recovery_Cnt();
#endif
	//to 关机模式
	To_Power_Off();
	//设置电机转速
	Data_Set_Current_Speed(0);//注意,需要在切完运行状态后再设置速度,如"暂停"

	Led_Button_On(0x0F);	// 按键
	
	// 后台定时器
	//BlackGround_Task_Off();
	Set_DataAddr_Value(MB_FUNC_READ_INPUT_REGISTER, MB_LCD_MAPPING_SYMBOL, 0);
	Set_DataValue_Len(MB_FUNC_READ_INPUT_REGISTER,MB_LCD_MAPPING_MODE,(uint8_t *)show_mapping,8);
	
	//退出100档位模式
	Special_Status_Delete(SPECIAL_BIT_SPEED_100_GEAR);
	
	// 存储flash
	Write_MbBuffer_Now();
}

//	开机 进入自由暂停
void System_Power_On_To_Pause(void)
{
	Out_Of_Upgradation();
	Freertos_TaskResume_All();
	// 检查各模式 属性
	if(Check_Data_Init())
	{
		Write_MbBuffer_Now();
	}
	//	状态
	if(*p_System_Fault_Static > 0)
	//if(If_Fault_Recovery_Max())
		To_Fault_Menu(1);
	else
		To_Free_Mode_Pause();			// ui
	
	Led_Button_On(0x0F);	// 按键
	
	//System_Check_Timer_Update();
	// 后台定时器
	//BlackGround_Task_On();
}

//	开机画面
void System_Boot_Screens(void)
{
	
//******************  调试模式 **************************
#ifdef EXTERNAL_EMBED_HOME_SCREEN  // 电箱 驱动控制板
	return;
#endif
//*******************************************************
	
	osDelay(200);
	//全亮 2s
	//Buzzer_Click_Long_On(1);// 开机长响
	Breath_light_Max();
	TM1621_Buzzer_On();
	TM1621_Show_All();
	osDelay(500);
	TM1621_Buzzer_Off();
	osDelay(1600);
	Lcd_Show_Software_Version();
	osDelay(2000);
	//Breath_light_Off();
	
}

//	恢复出厂设置
void Restore_Factory_Settings(void)
{
	Set_System_State_Machine(OPERATION_MENU_STATUS);
	TM1621_Show_All();//全亮 3s*/
#if IS_EMBED_SYSTEM_TYPE(SYSTEM_PRODUCT_PROJECT_NAME)
	#ifdef EXTERNAL_EMBED_EXTERNAL_SCREEN
		MainModbus_Send_Cmd = 0xAE57;
		BT_Module_AT_Factory();
	#endif
#else
	BT_Module_AT_Factory();
#endif
	// data 恢复
	App_Data_ReInit();
	TM1621_Buzzer_Off();
	// wifi 恢复
	//TM1621_Show_All();
	//osDelay(500);
	//TM1621_Buzzer_Off();
	//osDelay(1500);
	//System_Power_Off();
	SysSoftReset();// 软件复位
	// 返回 自由模式 初始状态
	
}

//	OTA
uint8_t System_To_OTA(void)
{
	if(Motor_is_Start())
		return ERROR;
	
	return SUCCESS;
}


	
