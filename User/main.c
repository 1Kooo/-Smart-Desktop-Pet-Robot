#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "BlueTooth.h"
#include "Servo.h"
#include "PetAction.h"
#include "Face_Config.h"
#include "PWM.h"
#include "PowerDetection.h"
#include "Variable.h"
#include "Led_Breathing.h"
#include "FreeRTOS.h"
#include "task.h"

extern void xPortSysTickHandler(void);  /* 由 FreeRTOS 的 port.c 提供，转发 SysTick 节拍 */


/*任务函数声明*/
static void vDisplayTask(void *pvParameters);
static void vActionTask(void *pvParameters);

int main(void)
{
	GetBattery_Init();//电量检测初始化
	Servo_Init();//舵机初始化
	OLED_Init();//OLED初始化
	BlueTooth_Init();//蓝牙初始化

	OLED_ShowImage(0,0,128,64,Face_eyes);
	OLED_Update();
	
	/*创建任务：显示任务 + 动作任务（原while(1)里的两件事拆成并发任务）*/
	xTaskCreate(vDisplayTask, "Display", 256, NULL, 1, NULL);
	xTaskCreate(vActionTask,  "Action",  256, NULL, 1, NULL);

	/*启动调度器，main从此不再返回；后续由任务接管*/
	vTaskStartScheduler();

	while(1);  // 调度器启动失败时的兜底（正常不会到这里）
}

/*显示任务：周期刷新表情与电量*/
static void vDisplayTask(void *pvParameters)
{
	(void)pvParameters;
	for(;;)
	{
		Face_Config();                  // 读Face_Mode/CurBattery刷新OLED
		vTaskDelay(pdMS_TO_TICKS(50));  // 每50ms刷新一次，期间释放CPU
	}
}

/*动作任务：执行舵机动作序列*/
static void vActionTask(void *pvParameters)
{
	(void)pvParameters;
	for(;;)
	{
		PetAction_Perform();            // 内部Delay_ms在RTOS下已转vTaskDelay
		vTaskDelay(pdMS_TO_TICKS(20));  // 让出CPU，使显示任务能并发运行
	}
}

/*每20ms进一次中断（前台）：电量采样 + 呼吸灯，不调用任何RTOS API，安全*/
void TIM3_IRQHandler(void)
{
	if(TIM_GetITStatus(TIM3,TIM_IT_Update)==SET)
	{	
		/*电量检测*/
		GetCur_Power();
		/*呼吸灯*/
		LED_Breathing();
		
		TIM_ClearITPendingBit(TIM3,TIM_IT_Update);
	}
}

/*SysTick：FreeRTOS系统节拍（1ms），由FreeRTOSConfig.h配置，此处转发给内核*/
void SysTick_Handler(void)
{
	xPortSysTickHandler();
}
