/**
******************************************************************************
* @file    		Compilation_Function.h
* @brief   		编译功能&版本
*
*
* @author			WQG
* @versions   v1.0
* @date   		2025-5-12
******************************************************************************
*/
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __COMPILATION_FUNCTION_H__
#define __COMPILATION_FUNCTION_H__


#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/

/* Exported types ------------------------------------------------------------*/



/* Exported macro ------------------------------------------------------------*/


/*========================================== <main.h> macro ====================================================*/
/**
******************************************************************************
* 系统宏定义
******************************************************************************
*/

//#define SYSTEM_DEBUG_MODE								1	// 调试模式
//#define SYSTEM_LONG_RUNNING_MODE				1	// 老化模式
//#define SYSTEM_SHOW_MODEL_MACHINE				1	// 展示样机  (不报故障)
//#define SYSTEM_DRIVER_BOARD_TOOL				1	// 驱动板工装 ||  厂内模式
//#define SYSTEM_DRIVER_7_POLE_MOTOR				1	// 7对极电机

/**
******************************************************************************
* 项目 版本
******************************************************************************
*/
//=================================================================================================
//******************  项目名称 选择 ****************************************
#define PRODUCT_NAME_EXTERNAL_ELLIPTICAL_01				1		// 外挂式  椭圆款
#define PRODUCT_NAME_EXTERNAL_SQUARE_02						2		// 外挂式  方形款
#define PRODUCT_NAME_EXTERNAL_EMBED_H_03					3		// 嵌入式  横款
#define PRODUCT_NAME_EXTERNAL_ELLIPTICAL_04				4		// 外挂式  椭圆款 C端 北美市场 110v  1000w电源
#define PRODUCT_NAME_EXTERNAL_EMBED_SQUARE_05			5		// 嵌入式  方款 足球
#define PRODUCT_NAME_LOW_VOLTAGE_SQUARE_06				6		// 外挂式  方款 C端 北美市场 110v  1000w电源
#define PRODUCT_NAME_EXTERNAL_EMBED_MULIT_07			7		// 嵌入式  
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//--------------------------- 产品项目名称
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//版本
#define SYSTEM_PRODUCT_PROJECT_NAME						PRODUCT_NAME_EXTERNAL_EMBED_MULIT_07

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//默认机型码  200
#define INVERJET_DUAL_MOTOR_DEF_MODEL_CODE						1		

//=================================================================================================
//******************  流道 类型 ****************************************

#define SYSTEM_TAPERED_EIGHT_PARTITIONS_WATERWAY				1		// 渐缩 八隔 水道
#define SYSTEM_TAPERED_TUBE_FOOTBALL_WATERWAY						2		// 渐缩 足球 水道
#define SYSTEM_STRAIGHT_EIGHT_PARTITIONS_WATERWAY				3		// 直管 八隔 水道
#define SYSTEM_STRAIGHT_TUBE_FOOTBALL_WATERWAY					4		// 直管 足球 水道

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//--------------------------- 流道选择
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//流道
#ifdef SYSTEM_DRIVER_7_POLE_MOTOR
	#define SYSTEM_TUBE_WATERWAY_TYPE						SYSTEM_TAPERED_EIGHT_PARTITIONS_WATERWAY	// 直管 八隔 水道   qingguangwu  电机
#else
	#if ((SYSTEM_PRODUCT_PROJECT_NAME == PRODUCT_NAME_EXTERNAL_SQUARE_02) ||(SYSTEM_PRODUCT_PROJECT_NAME == PRODUCT_NAME_EXTERNAL_EMBED_SQUARE_05) )
		#define SYSTEM_TUBE_WATERWAY_TYPE						SYSTEM_STRAIGHT_TUBE_FOOTBALL_WATERWAY		// 直管 足球 水道
	#elif ((SYSTEM_PRODUCT_PROJECT_NAME == PRODUCT_NAME_EXTERNAL_EMBED_H_03) ||(SYSTEM_PRODUCT_PROJECT_NAME == PRODUCT_NAME_EXTERNAL_ELLIPTICAL_01) ||(SYSTEM_PRODUCT_PROJECT_NAME == PRODUCT_NAME_EXTERNAL_EMBED_MULIT_07) )
		#define SYSTEM_TUBE_WATERWAY_TYPE						SYSTEM_STRAIGHT_EIGHT_PARTITIONS_WATERWAY	// 直管 八隔 水道   
	#elif (SYSTEM_PRODUCT_PROJECT_NAME == PRODUCT_NAME_EXTERNAL_ELLIPTICAL_04)
		#define SYSTEM_TUBE_WATERWAY_TYPE						SYSTEM_TAPERED_EIGHT_PARTITIONS_WATERWAY	// 渐缩 八隔 水道
	#elif (SYSTEM_PRODUCT_PROJECT_NAME == PRODUCT_NAME_LOW_VOLTAGE_SQUARE_06)
		#define SYSTEM_TUBE_WATERWAY_TYPE						SYSTEM_TAPERED_TUBE_FOOTBALL_WATERWAY			// 渐缩 足球 水道
	#endif
#endif

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////  

#define IS_EMBED_SYSTEM_TYPE(x)				(((x) == PRODUCT_NAME_EXTERNAL_EMBED_H_03) || ((x) == PRODUCT_NAME_EXTERNAL_EMBED_SQUARE_05)  || ((x) == PRODUCT_NAME_EXTERNAL_EMBED_MULIT_07)  )
//=================================================================================================
//******************  硬件板 选择 ****************************************
#if IS_EMBED_SYSTEM_TYPE(SYSTEM_PRODUCT_PROJECT_NAME)
#define EXTERNAL_EMBED_EXTERNAL_SCREEN						1		// 外挂屏幕
//#define EXTERNAL_EMBED_HOME_SCREEN							1		// 电箱 主控板

#endif
//=================================================================================================
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#ifdef EXTERNAL_EMBED_HOME_SCREEN
	#define SYSTEM_MINOR_VERSION										50
#else
	#define SYSTEM_MINOR_VERSION										0
#endif

//#define SYSTEM_PATCH_VERSION										2

// 型号数量
#define MODEL_DIAL_INFO_NUMBER						(10)

#if IS_EMBED_SYSTEM_TYPE(SYSTEM_PRODUCT_PROJECT_NAME)
#define MODEL_DIAL_SWITCH_NUMBER					MODEL_DIAL_SWITCH_NUMBER_EMBED_H_03
#elif (SYSTEM_PRODUCT_PROJECT_NAME == PRODUCT_NAME_EXTERNAL_SQUARE_02)
#define MODEL_DIAL_SWITCH_NUMBER					MODEL_DIAL_SWITCH_NUMBER_SQUARE_02
#elif (SYSTEM_PRODUCT_PROJECT_NAME == PRODUCT_NAME_EXTERNAL_ELLIPTICAL_04)
#define MODEL_DIAL_SWITCH_NUMBER					MODEL_DIAL_SWITCH_NUMBER_ELLIPTICAL_04
#elif (SYSTEM_PRODUCT_PROJECT_NAME == PRODUCT_NAME_LOW_VOLTAGE_SQUARE_06)
#define MODEL_DIAL_SWITCH_NUMBER					MODEL_DIAL_SWITCH_NUMBER_SQUARE_06
#else
#define MODEL_DIAL_SWITCH_NUMBER					MODEL_DIAL_SWITCH_NUMBER_ELLIPTICAL_01
#endif

#define EXTERNAL_EMBED_SCREEN_TYPE						EXTERNAL_EMBED_EXTERNAL_SCREEN


/**
******************************************************************************
* 项目 任务
******************************************************************************
*/
#if IS_EMBED_SYSTEM_TYPE(SYSTEM_PRODUCT_PROJECT_NAME)
#ifdef EXTERNAL_EMBED_EXTERNAL_SCREEN				// 外挂屏幕

#define FREEROTS_TASK_REQUEST_MAIN_RS485							2		// 485 主
#define FREEROTS_TASK_REQUEST_BREATH_LEGHT						4		// 后台 led
#define FREEROTS_TASK_REQUEST_RS485_MODBUS						5		// 485 modbus
#define FREEROTS_TASK_REQUEST_MAIN										6		// 主任务
#define FREEROTS_TASK_REQUEST_KEY											7		// 按键
#define FREEROTS_TASK_REQUEST_MOTOR										8		// 驱动板
#define FREEROTS_TASK_REQUEST_WIFI										9		// wifi
#define FREEROTS_TASK_REQUEST_BT											10	// 蓝牙 遥控器

#endif

#ifdef EXTERNAL_EMBED_HOME_SCREEN					// 电箱 转接板

#define FREEROTS_TASK_REQUEST_MAIN_MODBUS							3		// modbus 主
//#define FREEROTS_TASK_REQUEST_BREATH_LEGHT						4		// 后台 led
#define FREEROTS_TASK_REQUEST_RS485_MODBUS						5		// 485 modbus
#define FREEROTS_TASK_REQUEST_MAIN										6		// 主任务
//#define FREEROTS_TASK_REQUEST_KEY											7		// 按键
#define FREEROTS_TASK_REQUEST_MOTOR										8		// 驱动板
//#define FREEROTS_TASK_REQUEST_WIFI										9		// wifi
//#define FREEROTS_TASK_REQUEST_BT											10		// 蓝牙 遥控器
#define FREEROTS_TASK_REQUEST_MODBUS_II								11		// 备用 Modbus
#endif

#else

//#define MONITOR_RS485_MODBUS_ADDR_CHANGE					  	1		// 监控 RS485 地址更改
//#define FREEROTS_TASK_REQUEST_BACKEND_MONITOR					  1		// 监控任务
//#define FREEROTS_TASK_REQUEST_MAIN_RS485							2		// 485 主
//#define FREEROTS_TASK_REQUEST_MAIN_MODBUS							3		// modbus 主
#define FREEROTS_TASK_REQUEST_BREATH_LEGHT						4		// 后台 led
#define FREEROTS_TASK_REQUEST_RS485_MODBUS						5		// 485 modbus
#define FREEROTS_TASK_REQUEST_MAIN										6		// 主任务
#define FREEROTS_TASK_REQUEST_KEY											7		// 按键
#define FREEROTS_TASK_REQUEST_MOTOR										8		// 驱动板
#define FREEROTS_TASK_REQUEST_WIFI										9		// wifi
#define FREEROTS_TASK_REQUEST_BT											10		// 蓝牙 遥控器

#endif

//=================================================================================================

/**
******************************************************************************
* 非标版本 custom-make   An external button  Pneumatic button
* 命名规则  CM_xx(国家or客户)_xxxxxx(定制功能描述)
******************************************************************************
*/


//*********************************************************************************************************************
// # 01
// 联络函 流水号			LLS-AJ20250429-48
//客户希望气动按钮能实现调速，逻辑为（20%，40%，60%，80%，100%，0%或者开机+关机）。可以作为客户定制软件版本
//*********************************************************************************************************************
//======================================================================================================
//-------------------------------------------------------------------------------------------
//#define CM_GERMANY_ONE_EXTERNAL_PNEUMATIC_BUTTON 					1

#ifdef CM_GERMANY_ONE_EXTERNAL_PNEUMATIC_BUTTON
#define CUSTOM_MAKE_1 					1
#else
#define CUSTOM_MAKE_1 					0
#endif
//-------------------------------------------------------------------------------------------
//======================================================================================================
//*********************************************************************************************************************

/*
#define CUSTOM_MAKE_2 					0
#define CUSTOM_MAKE_3 					0
#define CUSTOM_MAKE_4 					0
#define CUSTOM_MAKE_5 					0
#define CUSTOM_MAKE_6 					0
#define CUSTOM_MAKE_7 					0
#define CUSTOM_MAKE_8 					0
#define CUSTOM_MAKE_9 					0
#define CUSTOM_MAKE_10 					0
*/

//--------------------------------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------------------------------



// 定义宏列表（示例为10个，可按需增减）
#define CUSTOM_MAKE_LIST \
    X(CUSTOM_MAKE_1)     \
    X(CUSTOM_MAKE_2)     \
    X(CUSTOM_MAKE_3)     \
    X(CUSTOM_MAKE_4)     \
    X(CUSTOM_MAKE_5)     \
    X(CUSTOM_MAKE_6)     \
    X(CUSTOM_MAKE_7)     \
    X(CUSTOM_MAKE_8)     \
    X(CUSTOM_MAKE_9)     \
    X(CUSTOM_MAKE_10)

// 生成条件表达式
#define X(m) (m == 1) ||
// 设置目标宏
#if ( CUSTOM_MAKE_LIST 0 )
		#define SYSTEM_PATCH_VERSION										60
#else
		#define SYSTEM_PATCH_VERSION										6
#endif
#undef X

#ifdef __cplusplus
}
#endif

#endif /* __COMPILATION_FUNCTION_H__ */

