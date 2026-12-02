/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2023 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "iap.h"
#include "iwdg.h"
#include "gpio.h"
#include "pump.h"
#include "dev.h"
#include "modbus.h"
#include "subsystem.h"
#include "display.h"
#include "Breath_light.h"
#include "timing.h"
#include "key.h"
#include "motor.h"
#include "debug_protocol.h"	///////////////////////	串口调试

#include "macro_definition.h"				// 统一宏定义
#include "wifi_thread.h"				// wifi模组
#include "wifi.h"
#include "MainModbus.h"
#include "Modbus_II.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
#ifdef FREEROTS_TASK_REQUEST_BACKEND_MONITOR
osThreadId Monitor_TaskHandle;
#endif

#ifdef FREEROTS_TASK_REQUEST_MAIN_RS485
osThreadId Rs485Main_TaskHandle;
#endif

#ifdef FREEROTS_TASK_REQUEST_MAIN_MODBUS
osThreadId MainModbus_TaskHandle;
#endif

#ifdef FREEROTS_TASK_REQUEST_BREATH_LEGHT
osThreadId Breath_Light_TaHandle;
#endif

#ifdef FREEROTS_TASK_REQUEST_RS485_MODBUS
osThreadId Rs485_Modbus_TaHandle;
#endif

#ifdef FREEROTS_TASK_REQUEST_MAIN
osThreadId Main_TaskHandle;
#endif

#ifdef FREEROTS_TASK_REQUEST_KEY
osThreadId Key_Button_TaskHandle;
#endif

#ifdef FREEROTS_TASK_REQUEST_MOTOR
osThreadId Motor_TaskHandle;
#endif

#ifdef FREEROTS_TASK_REQUEST_WIFI
osThreadId wifi_moduleHandle;
#endif

#ifdef FREEROTS_TASK_REQUEST_BT
osThreadId BT_TaskHandle;
#endif

#ifdef FREEROTS_TASK_REQUEST_MODBUS_II
osThreadId Modbus_II_TaskHandle;
#endif

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */
#ifdef FREEROTS_TASK_REQUEST_BACKEND_MONITOR
void MonitorTask_Handler(void const * argument);
#endif

#ifdef FREEROTS_TASK_REQUEST_MAIN_RS485
void Rs485MainTask_Handler(void const * argument);
#endif

#ifdef FREEROTS_TASK_REQUEST_MAIN_MODBUS
void MainModbusTask_Handler(void const * argument);
#endif

#ifdef FREEROTS_TASK_REQUEST_BREATH_LEGHT
void Breath_Light_Handler(void const * argument);
#endif

#ifdef FREEROTS_TASK_REQUEST_RS485_MODBUS
void Rs485_Modbus_Handler(void const * argument);
#endif

#ifdef FREEROTS_TASK_REQUEST_MAIN
void Main_Handler(void const * argument);
#endif

#ifdef FREEROTS_TASK_REQUEST_KEY
void Key_Button_Handler(void const * argument);
#endif

#ifdef FREEROTS_TASK_REQUEST_MOTOR
void Motor_Handler(void const * argument);
#endif

#ifdef FREEROTS_TASK_REQUEST_WIFI
void wifi_module_Handler(void const * argument);
#endif

#ifdef FREEROTS_TASK_REQUEST_BT
void BT_Handler(void const * argument);
#endif

#ifdef FREEROTS_TASK_REQUEST_MODBUS_II
void Modbus_II_Task_Handler(void const * argument);
#endif



void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/* GetIdleTaskMemory prototype (linked to static allocation support) */
void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer, StackType_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize );

/* Hook prototypes */
void vApplicationTickHook(void);

/* USER CODE BEGIN 3 */
__weak void vApplicationTickHook( void )
{
   /* This function will be called by each tick interrupt if
   configUSE_TICK_HOOK is set to 1 in FreeRTOSConfig.h. User code can be
   added here, but the tick hook is called from an interrupt context, so
   code must not attempt to block, and only the interrupt safe FreeRTOS API
   functions can be used (those that end in FromISR()). */
}
/* USER CODE END 3 */

/* USER CODE BEGIN GET_IDLE_TASK_MEMORY */
static StaticTask_t xIdleTaskTCBBuffer;
static StackType_t xIdleStack[configMINIMAL_STACK_SIZE];

void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer, StackType_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize )
{
  *ppxIdleTaskTCBBuffer = &xIdleTaskTCBBuffer;
  *ppxIdleTaskStackBuffer = &xIdleStack[0];
  *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
  /* place for user code */
}
/* USER CODE END GET_IDLE_TASK_MEMORY */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
	/* definition and creation of Breath_Light_Ta */
	
#ifdef FREEROTS_TASK_REQUEST_BACKEND_MONITOR
  osThreadDef(MonitorTask, MonitorTask_Handler, osPriorityLow, 0, 128);
  Monitor_TaskHandle = osThreadCreate(osThread(MonitorTask), NULL);
#endif
	
#ifdef FREEROTS_TASK_REQUEST_MAIN_RS485
  osThreadDef(Rs485MainTask, Rs485MainTask_Handler, osPriorityAboveNormal, 0, 256);
  Rs485Main_TaskHandle = osThreadCreate(osThread(Rs485MainTask), NULL);
#endif

#ifdef FREEROTS_TASK_REQUEST_MAIN_MODBUS
  osThreadDef(MainModbusTask, MainModbusTask_Handler, osPriorityAboveNormal, 0, 256);
  MainModbus_TaskHandle = osThreadCreate(osThread(MainModbusTask), NULL);
#endif

#ifdef FREEROTS_TASK_REQUEST_BREATH_LEGHT
  /* definition and creation of Breath_Light_Ta */
  osThreadDef(Breath_Light_Ta, Breath_Light_Handler, osPriorityHigh, 0, 128);						//	2
  Breath_Light_TaHandle = osThreadCreate(osThread(Breath_Light_Ta), NULL);
#endif

#ifdef FREEROTS_TASK_REQUEST_RS485_MODBUS
  /* definition and creation of Rs485_Modbus_Ta */
  osThreadDef(Rs485_Modbus_Ta, Rs485_Modbus_Handler, osPriorityBelowNormal, 0, 128);		//	-1
  Rs485_Modbus_TaHandle = osThreadCreate(osThread(Rs485_Modbus_Ta), NULL);
#endif

#ifdef FREEROTS_TASK_REQUEST_MAIN
  /* definition and creation of Main_Task */
  osThreadDef(Main_Task, Main_Handler, osPriorityAboveNormal, 0, 128);									//	1
  Main_TaskHandle = osThreadCreate(osThread(Main_Task), NULL);
#endif

#ifdef FREEROTS_TASK_REQUEST_KEY
  /* definition and creation of Key_Button_Task */
  osThreadDef(Key_Button_Task, Key_Button_Handler, osPriorityRealtime, 0, 128);							//	3
  Key_Button_TaskHandle = osThreadCreate(osThread(Key_Button_Task), NULL);
#endif

#ifdef FREEROTS_TASK_REQUEST_MOTOR
  /* definition and creation of Motor_Task */
  osThreadDef(Motor_Task, Motor_Handler, osPriorityAboveNormal, 0, 256);								//	1
  Motor_TaskHandle = osThreadCreate(osThread(Motor_Task), NULL);
#endif

#ifdef FREEROTS_TASK_REQUEST_WIFI
/* definition and creation of wifi_module */
  osThreadDef(wifi_module, wifi_module_Handler, osPriorityBelowNormal, 0, 640);					//	-1 
  wifi_moduleHandle = osThreadCreate(osThread(wifi_module), NULL);
#endif

#ifdef FREEROTS_TASK_REQUEST_BT
  /* definition and creation of BT_Task */
  osThreadDef(BT_Task, BT_Handler, osPriorityNormal, 0, 128);													//	0   128
  BT_TaskHandle = osThreadCreate(osThread(BT_Task), NULL);
#endif

#ifdef FREEROTS_TASK_REQUEST_MODBUS_II
  /* definition and creation of Modbus_II_Task */
  osThreadDef(Modbus_II_Task, Modbus_II_Task_Handler, osPriorityAboveNormal, 0, 128);													//	1   128
  Modbus_II_TaskHandle = osThreadCreate(osThread(Modbus_II_Task), NULL);
#endif

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

}
/*typedef struct pcTaskName_Parameters
{
	UBaseType_t HighWaterMark;
	char TaskName[32];
}pcTaskName_Parameters;
*/
#ifdef FREEROTS_TASK_REQUEST_BACKEND_MONITOR
void MonitorTask_Handler(void const * argument)
{
	//static UBaseType_t uxHighWaterMark[10];
	//static char pcTaskName[10][32];
	//static pcTaskName_Parameters pTaskData[SYSTEM_THREAD_TASK_NUMBER_MAX];
	static UBaseType_t uxTaskCount;
	static TaskStatus_t pxTaskStatus[SYSTEM_THREAD_TASK_NUMBER_MAX];
	osDelay(5000); // 每5秒监控一次
	
	while(1) 
	{
		// 获取系统中任务数量
		uxTaskCount = uxTaskGetNumberOfTasks();
		if(uxTaskCount <= SYSTEM_THREAD_TASK_NUMBER_MAX)
		{
			// 获取所有任务状态
			uxTaskCount = uxTaskGetSystemState(pxTaskStatus, uxTaskCount, NULL);

			for (UBaseType_t i = 0; i < uxTaskCount; i++) 
			{
				if( (pxTaskStatus[i].xTaskNumber > 0) && (pxTaskStatus[i].xTaskNumber <= SYSTEM_THREAD_TASK_NUMBER_MAX) )
				{
					// 获取任务句柄和名称
					TaskHandle_t xTask = pxTaskStatus[i].xHandle;
					
					//char *pcTaskName = (char *)pxTaskStatus[i].pcTaskName;
					//memcpy(pTaskData[pxTaskStatus[i].xTaskNumber-1].TaskName,pxTaskStatus[i].pcTaskName,32);
					// 获取该任务的栈高水位线
					Set_DataAddr_Value(MB_FUNC_READ_INPUT_REGISTER, (MB_THREAD_STACK_SURPLUS_MONITOR + pxTaskStatus[i].xTaskNumber-1), uxTaskGetStackHighWaterMark(xTask));
					//pTaskData[pxTaskStatus[i].xTaskNumber-1].HighWaterMark = uxTaskGetStackHighWaterMark(xTask);
				}
				// 报警逻辑
				//if (uxHighWaterMark[i] < 20) {}
			}
		}
		osDelay(500); // 每0.5秒监控一次
	}
}
#endif


/* USER CODE BEGIN Rs485MainTask_Handler */
#ifdef FREEROTS_TASK_REQUEST_MAIN_RS485
/**
  * @brief  Function implementing the Breath_Light_Ta thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Rs485MainTask_Handler */
void Rs485MainTask_Handler(void const * argument)
{
  /* USER CODE BEGIN Rs485MainTask_Handler */
	uint8_t i;
	
	osDelay(1000);
	
	*p_Motor_Bus_Current = 0;
	*p_Motor_Reality_Power = 0;
	Rs485_Main_Read_Info(MAIN_MODBUS_ADAPTER_BOARD_ADDR);// 读 信息
	for(i=0; i<100; i++)
	{
		Rs485_Main_Handler();
		osDelay(RS485_MAIN_THREAD_LIFECYCLE);
	}
	Rs485_Main_Read_Parameter(MAIN_MODBUS_ADAPTER_BOARD_ADDR);// 读 参数
	//Rs485_Main_Read_Parameter(MAIN_MODBUS_ADAPTER_02_BOARD_ADDR);// 读 参数
  for(i=0; i<100; i++)
	{
		Rs485_Main_Handler();
		osDelay(RS485_MAIN_THREAD_LIFECYCLE);
	}
	Main_RS485_Read_Timer_Clean();
	Rs485_Main_Read_KeyBoard_Version();// 读 按钮板 版本
  for(i=0; i<100; i++)
	{
		Rs485_Main_Handler();
		osDelay(RS485_MAIN_THREAD_LIFECYCLE);
	}
	//补充 读驱动板版本
	Rs485_Main_Read_Info(MAIN_MODBUS_ADAPTER_BOARD_ADDR);// 读 信息
	for(i=0; i<100; i++)
	{
		Rs485_Main_Handler();
		osDelay(RS485_MAIN_THREAD_LIFECYCLE);
	}
	Rs485_Main_Read_Info(MAIN_MODBUS_ADAPTER_02_BOARD_ADDR);// 读 信息
	for(i=0; i<100; i++)
	{
		Rs485_Main_Handler();
		osDelay(RS485_MAIN_THREAD_LIFECYCLE);
	}
  /* Infinite loop */
  while(1)
  {
		HAL_IWDG_Refresh(&hiwdg);
		
		Rs485_Main_Tasker();
		
		Rs485_Main_Handler();
		osDelay(RS485_MAIN_THREAD_LIFECYCLE);
  }
  /* USER CODE END Rs485MainTask_Handler */
}
#endif
#ifdef FREEROTS_TASK_REQUEST_MAIN_MODBUS
/* USER CODE BEGIN MainModbusTask_Handler */
/**
* @brief Function implementing the MainModbus thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_BT_Handler */
void MainModbusTask_Handler(void const * argument)
{
  /* USER CODE BEGIN MainModbusTask_Handler */	
	System_Dial_Switch = Gpio_Get_Dial_Switch();
	Set_DataAddr_Value(MB_FUNC_READ_INPUT_REGISTER , MB_MACHINE_MODEL_CODE, System_Dial_Switch);	//	机型码
	osDelay(100);
	MainModbus_Config_Init();
	//osDelay(1000);
	
  /* Infinite loop */
  for(;;)
  {
		MainModbus_MsTimeout();
		
		HAL_IWDG_Refresh(&hiwdg);
		MainModbus_Handler();
		osDelay(RS485_MAIN_THREAD_LIFECYCLE);
  }
  /* USER CODE END MainModbusTask_Handler */
}
#endif
/* USER CODE BEGIN Header_Breath_Light_Handler */
/**
  * @brief  Function implementing the Breath_Light_Ta thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_Breath_Light_Handler */
void Breath_Light_Handler(void const * argument)
{
  /* USER CODE BEGIN Breath_Light_Handler */
	osDelay(POWER_ON_WAITE_TIME_TASK);
	App_Breath_light_Init();
	
  /* Infinite loop */
  while(1)
  {
		HAL_IWDG_Refresh(&hiwdg);
		
		App_Breath_light_Handler();
		
		osDelay(THREAD_PERIOD_BREATH_LIGHT_TASK);

  }
  /* USER CODE END Breath_Light_Handler */
}

/* USER CODE BEGIN Header_Rs485_Modbus_Handler */
/**
* @brief Function implementing the Rs485_Modbus_Ta thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_Rs485_Modbus_Handler */
void Rs485_Modbus_Handler(void const * argument)
{
  /* USER CODE BEGIN Rs485_Modbus_Handler */
	uint16_t time_cnt=0;
	
	Modbus_Init();
	HAL_IWDG_Refresh(&hiwdg);
	App_Data_Init();
	osDelay(1000);
  /* Infinite loop */
  while(1)
  {
		HAL_IWDG_Refresh(&hiwdg);

		Modbus_Handle_Task();
				
		if(System_is_OTA())
		{
			if(time_cnt++ > MODBUS_THREAD_ONE_SECOND)
			{
				time_cnt = 0;
				OTA_Time_Out();
			}
		}
		else
			OTA_Time_Clean();
		osDelay(THREAD_PERIOD_RS485_MODBUS_TASK);
  }
  /* USER CODE END Rs485_Modbus_Handler */
}

/* USER CODE BEGIN Header_Main_Handler */
/**
* @brief Function implementing the Main_Task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_Main_Handler */
void Main_Handler(void const * argument)
{
  /* USER CODE BEGIN Main_Handler */

	Set_Software_Version();
	App_Timing_Init();		//5s
	//mcu_get_system_time();
	osDelay(20);
	System_Check_Timer_Clean();

	//osDelay(POWER_ON_WAITE_TIME_TASK);
  /* Infinite loop */
  while(1)
  {
		HAL_IWDG_Refresh(&hiwdg);
		App_Timing_Handler();
		osDelay(THREAD_PERIOD_MAIN_TASK);
		
  }
  /* USER CODE END Main_Handler */
}

/* USER CODE BEGIN Header_Key_Button_Handler */
/**
* @brief Function implementing the Key_Button_Task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_Key_Button_Handler */
void Key_Button_Handler(void const * argument)
{
  /* USER CODE BEGIN Key_Button_Handler */

	App_Key_Init();
	//osDelay(POWER_ON_WAITE_TIME_TASK);
  /* Infinite loop */
  while(1)
  {
		HAL_IWDG_Refresh(&hiwdg);
		App_Key_Handler();
		osDelay(THREAD_PERIOD_KEY_BUTTON_TASK);
  }
  /* USER CODE END Key_Button_Handler */
}

/* USER CODE BEGIN Header_Motor_Handler */
/**
* @brief Function implementing the Motor_Task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_Motor_Handler */
void Motor_Handler(void const * argument)
{
  /* USER CODE BEGIN Motor_Handler */
	Metering_Receive_Init();
	Debug_Protocol_Init();
	//osDelay(POWER_ON_WAITE_TIME_TASK);

  /* Infinite loop */
  for(;;)
  {
		HAL_IWDG_Refresh(&hiwdg);
		App_Motor_Handler();
    osDelay(THREAD_PERIOD_MOTOR_TASK);
  }
  /* USER CODE END Motor_Handler */
}

/* USER CODE BEGIN Header_wifi_module_Handler */
/**
* @brief Function implementing the wifi_module thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_wifi_module_Handler */
void wifi_module_Handler(void const * argument)
{
  /* USER CODE BEGIN wifi_module_Handler */
	uint16_t time_cnt=0;
	
	osDelay(3000);

  /* Infinite loop */
  for(;;)
  {
		Wifi_Module_Handler();
		HAL_IWDG_Refresh(&hiwdg);
		
		if(System_is_OTA())
		{
			if(time_cnt++ > WIFI_THREAD_ONE_SECOND)
			{
				time_cnt = 0;
				OTA_Time_Out();
			}
		}
		else
			OTA_Time_Clean();
    osDelay(THREAD_PERIOD_WIFI_TASK);
  }
  /* USER CODE END wifi_module_Handler */
}

/* USER CODE BEGIN Header_BT_Handler */
/**
* @brief Function implementing the BT_Task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_BT_Handler */
void BT_Handler(void const * argument)
{
  /* USER CODE BEGIN BT_Handler */	
	BT_Modbus_Config_Init();
	osDelay(1000);
	BT_Module_AT_Init();// 6s
	//osDelay(1000);
  /* Infinite loop */
  for(;;)
  {
		BT_MsTimeout();
		
		HAL_IWDG_Refresh(&hiwdg);
		BT_Module_Handler();
		osDelay(THREAD_PERIOD_BT_TASK);
  }
  /* USER CODE END BT_Handler */
}

#ifdef FREEROTS_TASK_REQUEST_MODBUS_II
/* USER CODE BEGIN Modbus_II_Task_Handler */
/**
* @brief Function implementing the Modbus_II thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_Modbus_II_Handler */
void Modbus_II_Task_Handler(void const * argument)
{
  /* USER CODE BEGIN Modbus_II_Task_Handler */	
	Modbus_II_Config_Init();
	//osDelay(1000);
	
  /* Infinite loop */
  for(;;)
  {
		Modbus_II_MsTimeout();
		
		HAL_IWDG_Refresh(&hiwdg);
		Modbus_II_Handler();
		osDelay(RS485_MAIN_THREAD_LIFECYCLE);
  }
  /* USER CODE END Modbus_II_Task_Handler */
}
#endif

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

