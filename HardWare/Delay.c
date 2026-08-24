#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"

/**
  * @brief  微秒级延时
  * RTOS未启动时：用SysTick忙等（初始化阶段）
  * RTOS启动后：用软件空循环近似（绝不操作SysTick，否则破坏FreeRTOS节拍）
  * @param  xus 延时时长，范围：0~233015
  * @retval 无
  */
void Delay_us(uint32_t xus)
{
	if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
	{
		/*RTOS运行后禁止重配SysTick，改用空循环近似微秒延时*/
		volatile uint32_t i;
		for (i = 0; i < xus * 8; i ++);   // 72MHz下粗略近似，仅用于短延时
	}
	else
	{
		SysTick->LOAD = 72 * xus;				//设置定时器重装值
		SysTick->VAL = 0x00;					//清空当前计数值
		SysTick->CTRL = 0x00000005;				//设置时钟源为HCLK，启动定时器
		while(!(SysTick->CTRL & 0x00010000));	//等待计数到0
		SysTick->CTRL = 0x00000004;				//关闭定时器
	}
}

/**
  * @brief  毫秒级延时
  * RTOS未启动时：原SysTick忙等
  * RTOS启动后：转vTaskDelay，主动释放CPU交给调度器（体现多任务优势）
  * @param  xms 延时时长，范围：0~4294967295
  * @retval 无
  */
void Delay_ms(uint32_t xms)
{
	if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
	{
		vTaskDelay(pdMS_TO_TICKS(xms));
	}
	else
	{
		while(xms--)
		{
			Delay_us(1000);
		}
	}
}
 
/**
  * @brief  秒级延时
  * @param  xs 延时时长，范围：0~4294967295
  * @retval 无
  */
void Delay_s(uint32_t xs)
{
	while(xs--)
	{
		Delay_ms(1000);
	}
} 
