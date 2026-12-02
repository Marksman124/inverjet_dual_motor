/**
******************************************************************************
* @file				state_machine.c
* @brief			状态机 
*
* @author			WQG
* @versions		v1.0
* @date				2024-6-15
******************************************************************************
*/

/* Includes ------------------------------------------------------------------*/
#include "state_machine.h"
#include "timing.h"
#include "key.h"
/* Private includes ----------------------------------------------------------*/


/* Private typedef -----------------------------------------------------------*/


/* Private define ------------------------------------------------------------*/


/* Private macro -------------------------------------------------------------*/


/* Private variables ---------------------------------------------------------*/

// 特别状态 位
uint8_t Special_Status_Bit = 0;
// 特别状态 位
uint8_t Active_Water_Mode = 0;

/* Private function prototypes -----------------------------------------------*/


/* Private user code ---------------------------------------------------------*/
//------------------- 硬件 & 驱动 ----------------------------
// 初始化
void App_State_Machine_Init(void)
{
	*p_System_State_Machine = POWER_OFF_STATUS;  //状态机
	
	Special_Status_Bit = 0;
}

//-----------------------------------------------------------------------------------------------
//******************************************************************************************
//------------- 模式发生切换 ------------------------------------
// machine: 新状态机
void Check_Mode_Change(uint16_t machine)
{
	if(Get_System_State_Machine() != machine)
	{
		Clean_Automatic_Shutdown_Timer();	// 清除 自动关机计时器
		Clean_Timing_Timer_Cnt();					// 清除运行(timing) 计时器
		
		//	切换模式时
		if(Is_Change_System_Mode(machine))
		{
			Train_Mode_No_Data_ReInit(*p_PMode_Now);//清除训练计划
			Train_Mode_Info_Data_Init();// 恢复训练计划
			if((Get_System_State_Mode() == SURFING_MODE_NUMBER_ID) && System_Mode_Time())
			{
				Set_DataAddr_Value(MB_FUNC_READ_INPUT_REGISTER , MB_ACTIVE_WATER_MODE_STATIC, 0);		// 退出活水
			}
			else
			{
				Finish_Statistics_Upload();			// 上传<统计数据>
			}
		}
	}
}

//------------------- 设置状态机  ----------------------------

uint8_t Set_System_State_Machine(uint8_t val)
{
	if(val >= SYSTEM_STATE_END) //溢出
		return 0;
//-----------------  展示样机 -------------------------
#ifdef SYSTEM_SHOW_MODEL_MACHINE
	if(val == ERROR_DISPLAY_STATUS)
		return 0;
#endif
	
	Check_Mode_Change(val);
	
	*p_System_State_Machine = val;
	
	// 模式
	if(System_Mode_Train())
	{
		if(Get_System_State_Mode() == 0)
		{
			Set_System_State_Mode(SYSTEM_MODE_TRAIN_P1);
			Set_Pmode_Period_Now(0);
		}
	}
	
	return 1;
}


//------------------- 获取状态机  ----------------------------

uint8_t Get_System_State_Machine(void)
{
	return *p_System_State_Machine;
}

//******************************************************************************************
//-----------------------------------------------------------------------------------------------

//-----------------------------------------------------------------------------------------------
//******************************************************************************************
//------------------- 设置 模式(Pn)  ----------------------------

uint8_t Set_System_State_Mode(uint8_t val)
{
	if(val > (TRAINING_MODE_NUMBER_MAX + 1)) //溢出
		return 0;
		
	//	切换模式时
	if(val != *p_PMode_Now)
	{
		Set_Pmode_Period_Now(0);
		Train_Mode_No_Data_ReInit(*p_PMode_Now);//清除训练计划
		Finish_Statistics_Upload();			// 上传<统计数据>
		Clean_Timing_Timer_Cnt();				// 清除运行(timing) 计时器
		Train_Mode_Info_Data_Init();// 恢复训练计划
	}
	
	*p_PMode_Now = val;
	
	return 1;
}


//------------------- 获取 模式  ----------------------------

uint8_t Get_System_State_Mode(void)
{
	return *p_PMode_Now;
}

//******************************************************************************************
//-----------------------------------------------------------------------------------------------


//------------------- 快速获取状态  ----------------------------

// 电机启动状态
uint8_t Motor_is_Start(void)
{
	if((*p_System_State_Machine == FREE_MODE_STARTING) || (*p_System_State_Machine == FREE_MODE_RUNNING) 
			|| (*p_System_State_Machine == TIMING_MODE_STARTING) || (*p_System_State_Machine == TIMING_MODE_RUNNING)
			|| (*p_System_State_Machine == TRAINING_MODE_STARTING) || (*p_System_State_Machine == TRAINING_MODE_RUNNING))
	return 1;
	else
		return 0;
}

// 正常工作状态
uint8_t System_is_Normal_Operation(void)
{
	if((*p_System_State_Machine >= FREE_MODE_INITIAL) && (*p_System_State_Machine <= TRAINING_MODE_STOP))
		return 1;
	else
		return 0;
}

// 初始状态
uint8_t System_is_Initial(void)
{
	if((*p_System_State_Machine == FREE_MODE_INITIAL) || (*p_System_State_Machine == TIMING_MODE_INITIAL) || (*p_System_State_Machine == TRAINING_MODE_INITIAL))
		return 1;
	else
		return 0;
}

// 启动状态
uint8_t System_is_Starting(void)
{
	if((*p_System_State_Machine == FREE_MODE_STARTING) || (*p_System_State_Machine == TIMING_MODE_STARTING) || (*p_System_State_Machine == TRAINING_MODE_STARTING))
		return 1;
	else
		return 0;
}

// 运行状态
uint8_t System_is_Running(void)
{
	if((*p_System_State_Machine == FREE_MODE_RUNNING) || (*p_System_State_Machine == TIMING_MODE_RUNNING) || (*p_System_State_Machine == TRAINING_MODE_RUNNING))
		return 1;
	else
		return 0;
}

// 暂停状态
uint8_t System_is_Pause(void)
{
	if((*p_System_State_Machine == FREE_MODE_SUSPEND) || (*p_System_State_Machine == TIMING_MODE_SUSPEND) || (*p_System_State_Machine == TRAINING_MODE_SUSPEND))
		return 1;
	else
		return 0;
}

// 结束状态
uint8_t System_is_Stop(void)
{
	if((*p_System_State_Machine == FREE_MODE_STOP) || (*p_System_State_Machine == TIMING_MODE_STOP) || (*p_System_State_Machine == TRAINING_MODE_STOP))
		return 1;
	else
		return 0;
}

// 操作菜单
uint8_t System_is_Operation(void)
{
	if(*p_System_State_Machine == OPERATION_MENU_STATUS)
		return 1;
	else
		return 0;
}

// 故障界面
uint8_t System_is_Error(void)
{
	if(*p_System_State_Machine == ERROR_DISPLAY_STATUS)
		return 1;
	else
		return 0;
}

// 关机
uint8_t System_is_Power_Off(void)
{
	if(*p_System_State_Machine == POWER_OFF_STATUS)
		return 1;
	else
		return 0;
}

// OTA
uint8_t System_is_OTA(void)
{
	if(*p_System_State_Machine == OTA_UPGRADE_STATUS)
		return 1;
	else
		return 0;
}

// Working
uint8_t System_is_Working(void)
{
	if( (*p_System_State_Machine >= FREE_MODE_INITIAL) && (*p_System_State_Machine <= TRAINING_MODE_STOP))
		return 1;
	else
		return 0;
}

// 自由 模式
uint8_t System_Mode_Free(void)
{
	if( (*p_System_State_Machine >= FREE_MODE_INITIAL) && (*p_System_State_Machine <= FREE_MODE_STOP))
		return 1;
	else
		return 0;
}

// 定时 模式
uint8_t System_Mode_Time(void)
{
	if( (*p_System_State_Machine >= TIMING_MODE_INITIAL) && (*p_System_State_Machine <= TIMING_MODE_STOP))
		return 1;
	else
		return 0;
}

// 训练 模式
uint8_t System_Mode_Train(void)
{
	if( (*p_System_State_Machine >= TRAINING_MODE_INITIAL) && (*p_System_State_Machine <= TRAINING_MODE_STOP))
		return 1;
	else
		return 0;
}

// 冲浪 模式
uint8_t System_Mode_Surf(void)
{
	if( System_Mode_Train() && (Get_System_State_Mode() == SURFING_MODE_NUMBER_ID))
		return 1;
	else
		return 0;
}


//------------------- 更改状态 不改变模式  ----------------------------
// --> 初始状态 （不更改模式）
void Arbitrarily_To_Initial(void)
{
	Special_Status_Delete(SPECIAL_BIT_SKIP_INITIAL);
	Clean_Timing_Timer_Cnt();
	
	if(System_is_Initial())
		return;
	else if(System_is_Starting())
		*p_System_State_Machine -= 1;
	else if(System_is_Running())
		*p_System_State_Machine -= 2;
	else if(System_is_Pause())
		*p_System_State_Machine -= 3;
	else if(System_is_Stop())
		*p_System_State_Machine -= 4;
	
	return;
}
	
// --> 启动状态 （不更改模式）
void Arbitrarily_To_Starting(void)
{
	Special_Status_Delete(SPECIAL_BIT_SKIP_INITIAL);
	Clean_Timing_Timer_Cnt();
	
	if(System_is_Initial())
		*p_System_State_Machine += 1;
	else if(System_is_Starting())
		return;
	else if(System_is_Running())
		*p_System_State_Machine -= 1;
	else if(System_is_Pause())
		*p_System_State_Machine -= 2;
	else if(System_is_Stop())
		*p_System_State_Machine -= 3;
	
	return;
}

// --> 运行状态 （不更改模式）
void Arbitrarily_To_Running(void)
{
	Special_Status_Delete(SPECIAL_BIT_SKIP_INITIAL);
	Clean_Timing_Timer_Cnt();
	
	if(System_is_Initial())
		*p_System_State_Machine += 2;
	else if(System_is_Starting())
		*p_System_State_Machine += 1;
	else if(System_is_Running())
		return;
	else if(System_is_Pause())
		*p_System_State_Machine -= 1;
	else if(System_is_Stop())
		*p_System_State_Machine -= 2;
	
	return;
}

// --> 暂停状态 （不更改模式）
void Arbitrarily_To_Pause(void)
{
	Special_Status_Delete(SPECIAL_BIT_SKIP_INITIAL);
	Clean_Timing_Timer_Cnt();
	
	if(System_is_Initial())
		*p_System_State_Machine += 3;
	else if(System_is_Starting())
		*p_System_State_Machine += 2;
	else if(System_is_Running())
		*p_System_State_Machine += 1;
	else if(System_is_Pause())
		return;
	else if(System_is_Stop())
		*p_System_State_Machine -= 1;
	
	Clean_Automatic_Shutdown_Timer();
	return;
}

// --> 结束状态 （不更改模式）
void Arbitrarily_To_Stop(void)
{
	Special_Status_Delete(SPECIAL_BIT_SKIP_INITIAL);
	Clean_Timing_Timer_Cnt();
	
	if(System_is_Initial())
		*p_System_State_Machine += 4;
	else if(System_is_Starting())
		*p_System_State_Machine += 3;
	else if(System_is_Running())
		*p_System_State_Machine += 2;
	else if(System_is_Pause())
		*p_System_State_Machine += 1;
	else if(System_is_Stop())
		return;
	
	Motor_Speed_Target_Set(0);
	Clean_Automatic_Shutdown_Timer();
	return;
}

//------------------- 判断 状态 & 模式  ----------------------------
// 	模式 是否发生变化 
//	1:是  0:否
uint8_t Is_Change_System_Mode(uint16_t machine)
{
	uint8_t result = 1;
	
	switch(machine)
	{
		case POWER_OFF_STATUS:			//	关机
			if(System_is_Power_Off())
				result = 0;
		break;
	//自由模式
		case FREE_MODE_INITIAL:				//	1		初始状态	
		case FREE_MODE_STARTING:			//			启动中
		case FREE_MODE_RUNNING:				//			运行中
		case FREE_MODE_SUSPEND:				//			暂停
		case FREE_MODE_STOP:					//	5		结束
			if(System_Mode_Free())
				result = 0;
		break;
	//定时模式
		case TIMING_MODE_INITIAL:			//	6		初始状态
		case TIMING_MODE_STARTING:		//			启动中
		case TIMING_MODE_RUNNING:			//			运行中
		case TIMING_MODE_SUSPEND:			//			暂停
		case TIMING_MODE_STOP:				//	10	结束
			if(System_Mode_Time())
				result = 0;
		break;
	//训练模式
		case TRAINING_MODE_INITIAL:		//	11	初始状态
		case TRAINING_MODE_STARTING:	//			启动中
		case TRAINING_MODE_RUNNING:		//			运行中
		case TRAINING_MODE_SUSPEND:		//			暂停
		case TRAINING_MODE_STOP:			//	15	结束
			if(System_Mode_Train())
				result = 0;
		break;
	
	// 其它状态
		case OPERATION_MENU_STATUS:		//			操作菜单
			if(System_is_Operation())
				result = 0;
		break;
		case ERROR_DISPLAY_STATUS:		//			故障界面
			if(System_is_Error())
				result = 0;
		break;
		case OTA_UPGRADE_STATUS:			//			OTA 升级
			if(System_is_OTA())
				result = 0;
		break;
			
		default:
			break;
	}
	
	return result;
}


//------------------- 特别状态 机  ----------------------------

// 添加 特别状态 标志
void Special_Status_Add(uint8_t num)
{
	Special_Status_Bit |= num;
}


// 删除 特别状态 标志
void Special_Status_Delete(uint8_t num)
{
	Special_Status_Bit &= ~num;
}

// 获取 特别状态 标志
uint8_t Special_Status_Get(uint8_t num)
{
	return (Special_Status_Bit & num);
}

//------------------- 运行参数设置接口 ----------------------------
// 是否接收控制
uint8_t System_Para_External_Control(System_Ctrl_Mode_Type_enum ctrler)
{
	switch(ctrler)
	{
		case CTRL_FROM_KEY:				//	按键
			return 1;
		case CTRL_FROM_WIFI:						//	wifi
			if(If_Accept_External_Control(BLOCK_WIFI_CONTROL) == 0)
				return 0;
			break;
		case CTRL_FROM_BT:							//	蓝牙
			if(If_Accept_External_Control(BLOCK_BLUETOOTH_CONTROL) == 0)
				return 0;
			break;
		case CTRL_FROM_RS485:					//	modbus 485	
			if(If_Accept_External_Control(BLOCK_MODBUS_CONTROL) == 0)
				return 0;
			break;
	}
	return 1;
}

// 模式
void System_Para_Set_PMode(uint16_t pmode, System_Ctrl_Mode_Type_enum ctrler)
{
	if(System_Para_External_Control(ctrler))
	{
		Set_System_State_Mode(pmode);
		
		Set_Ctrl_Mode_Type(ctrler);//标记控制来源
	}
	if(ctrler == CTRL_FROM_RS485)
		Set_DataAddr_Value(MB_FUNC_READ_INPUT_REGISTER,  MB_SYSTEM_WORKING_MODE, pmode);
}

// 状态机
void System_Para_Set_Status(uint16_t status, System_Ctrl_Mode_Type_enum ctrler)
{
	if(System_Para_External_Control(ctrler))
	{
		if(status <= TRAINING_MODE_STOP)
		{
			//	切换模式时
			if(Is_Change_System_Mode(status))
			{
				Set_System_State_Machine(status);
				Check_OP_All();		// 确保参数合法
			}
			else
			{
				Set_System_State_Machine(status);
				OP_Update_Mode();
			}
			
			Set_Ctrl_Mode_Type(ctrler);//标记控制来源
		}
	}
	if(ctrler == CTRL_FROM_RS485)
		Set_DataAddr_Value(MB_FUNC_READ_INPUT_REGISTER,  MB_SYSTEM_WORKING_STATUS, status);
}

// 速度
void System_Para_Set_Speed(uint16_t speed, System_Ctrl_Mode_Type_enum ctrler)
{
	if(System_Para_External_Control(ctrler))
	{
		Set_OP_ShowNow_Speed(speed);

		Set_Ctrl_Mode_Type(ctrler);//标记控制来源
		// 保存
		Update_OP_Speed();
		
		if(Motor_is_Start())
		{
			Motor_Speed_Target_Set(*p_OP_ShowNow_Speed);
			Special_Status_Add(SPECIAL_BIT_SPEED_CHANGE);
		}
	}
	if(ctrler == CTRL_FROM_RS485)
		Set_DataAddr_Value(MB_FUNC_READ_INPUT_REGISTER,  MB_MOTOR_CURRENT_SPEED, speed);
}

// 时间
void System_Para_Set_Time(uint16_t time, System_Ctrl_Mode_Type_enum ctrler)
{
	if(System_Para_External_Control(ctrler))
	{
		if(time >= MOTOR_TIME_SHOW_MAX)
			time = MOTOR_TIME_SHOW_MAX - 1;
		
		*p_OP_ShowNow_Time = time;
		Set_Ctrl_Mode_Type(ctrler);//标记控制来源
		
		if(System_Mode_Time() && (Get_System_State_Machine() != TIMING_MODE_INITIAL))
		{
			Set_System_State_Machine(TIMING_MODE_INITIAL);
		}
	
		// 保存
		Update_OP_Time();
	}
	if(ctrler == CTRL_FROM_RS485)
		Set_DataAddr_Value(MB_FUNC_READ_INPUT_REGISTER,  MB_MOTOR_CURRENT_TIME, time);
}

uint8_t Is_Active_Water_Mode_Now(void)
{
#if IS_EMBED_SYSTEM_TYPE(SYSTEM_PRODUCT_PROJECT_NAME)
	if((Get_System_State_Mode() == SURFING_MODE_NUMBER_ID) && System_Mode_Time() && Get_DataAddr_Value(MB_FUNC_READ_INPUT_REGISTER , MB_ACTIVE_WATER_MODE_STATIC) ==0xAA)
		return TRUE;
	else
		return FALSE;
#else
	return FALSE;
#endif
}


uint8_t Get_In_Active_Water_Mode(uint8_t speed, uint16_t time)
{
#if IS_EMBED_SYSTEM_TYPE(SYSTEM_PRODUCT_PROJECT_NAME)
	if(System_is_Power_Off())
	{
		Set_DataAddr_Value(MB_FUNC_READ_INPUT_REGISTER , MB_ACTIVE_WATER_MODE_STATIC, 0xAA);		// 进入活水
		
		Set_System_State_Machine(TIMING_MODE_RUNNING);
		Set_System_State_Mode(SURFING_MODE_NUMBER_ID);
		Set_OP_ShowNow_Speed(speed);
		Motor_Speed_Target_Set(*p_OP_ShowNow_Speed);
		
		if(time >= MOTOR_TIME_SHOW_MAX)
			time = MOTOR_TIME_SHOW_MAX - 1;
		*p_OP_ShowNow_Time = time;
		
		return TRUE;
	}
	else
		return FALSE;
#else
	return FALSE;
#endif
}

uint8_t Check_User_Defined_Mode_Legal(void)
{
	//第一个
	if((Is_Speed_Legal(p_OP_PMode[USER_DEFINED_MODE_NUMBER_ID-1][0].speed) == 0) || (Is_Time_Legal(p_OP_PMode[USER_DEFINED_MODE_NUMBER_ID-1][0].time) == 0))
		return FALSE;
	
	for(uint8_t y=1; y<TRAINING_MODE_PERIOD_MAX; y++)
	{
		if(p_OP_PMode[USER_DEFINED_MODE_NUMBER_ID-1][y].time <= p_OP_PMode[USER_DEFINED_MODE_NUMBER_ID-1][y-1].time)
		{
			if(p_OP_PMode[USER_DEFINED_MODE_NUMBER_ID-1][y].time == 0)
				return TRUE;
			else
				return FALSE;
		}
		
		if(Is_Speed_Legal(p_OP_PMode[USER_DEFINED_MODE_NUMBER_ID-1][y].speed) == 0)
			return FALSE;
	}
	
	return TRUE;
}

uint8_t Get_In_User_Defined_Mode(uint8_t speed, uint16_t time)
{
	if(Check_User_Defined_Mode_Legal() == 0)
		return FALSE;
	
	Special_Status_Delete(SPECIAL_BIT_SKIP_INITIAL);
	Set_System_State_Machine(TRAINING_MODE_INITIAL);
	Set_System_State_Mode(USER_DEFINED_MODE_NUMBER_ID);
	Special_Status_Delete(SPECIAL_BIT_SKIP_STARTING);
	
	p_OP_ShowLater->time = 0;
	
	Set_OP_ShowNow_Speed( p_OP_PMode[USER_DEFINED_MODE_NUMBER_ID-1][0].speed);
	*p_OP_ShowNow_Time = 0;
	
	
	LCD_Show_Bit |= STATUS_BIT_PERCENTAGE;
	
	
	return TRUE;
	
}

