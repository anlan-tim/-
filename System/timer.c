#include "timer.h"
#include "stm32f10x.h" 
#include "Delay.h"
extern uint8_t Alarm_Flag;//火灾报警标志位

//系统中断分组设置化
void NVIC_Configuration(void)
{
	// 配置NVIC中断优先级分组
    // 选择分组2：抢占优先级占2位（0-3），子优先级占2位（0-3）
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);	//设置NVIC中断分组2:2位抢占优先级，2位响应优先级

}

/**********************************
***********************************
公共系统定时器(tim2)初始化 
负责数据采集、oled显示、数据上传、命令接收    
***********************************
**********************************/
void TIM2_Int_Init(void)
{
	
  	TIM_TimeBaseInitTypeDef TIM_TimeBaseStruct;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2,ENABLE); //时钟使能
	
	// 每次中断间隔约为10ms
	TIM_DeInit(TIM2);
	TIM_TimeBaseStruct.TIM_Period=20;//自动重装载值
	TIM_TimeBaseStruct.TIM_Prescaler=35999;//预分频 频率为2000hz 周期500us
	TIM_TimeBaseStruct.TIM_ClockDivision=TIM_CKD_DIV1;//设置时钟分频,选择不分频
	TIM_TimeBaseStruct.TIM_CounterMode=TIM_CounterMode_Up;//向上计数
	TIM_TimeBaseInit(TIM2,&TIM_TimeBaseStruct); 

	TIM_ClearFlag(TIM2,TIM_IT_Update);// 清除TIM2的更新事件（溢出）中断标志，防止误触发。

	//中断优先级NVIC设置
	NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn; //TIM3中断
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;  //抢占优先级
//	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;  //从优先级
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE; //IRQ通道被使能
	NVIC_Init(&NVIC_InitStructure); //初始化NVIC寄存器
	
	TIM_ITConfig(TIM2,TIM_IT_Update,ENABLE); //使能指定的TIM2中断,允许更新中断
	TIM_Cmd(TIM2,ENABLE); //使能TIMx
	
  	// *(uint16_t*)(&SysTickBit)=0;
}

//通用定时器3中断初始化负责蜂鸣器、LED声光报警
//这里时钟选择为APB1的2倍，而APB1为36M 周期为100毫秒
void TIM3_Int_Init(void)
{
    TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
	NVIC_InitTypeDef NVIC_InitStructure;

	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE); //时钟使能
	
	//定时器TIM3初始化
	//定时器TIM3初始化
	TIM_TimeBaseStructure.TIM_Period = 999; //设置在下一个更新事件装入活动的自动重装载寄存器周期的值	
	TIM_TimeBaseStructure.TIM_Prescaler =7199; //设置用来作为TIMx时钟频率除数的预分频值
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1; //设置时钟分割:TDTS = Tck_tim
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  //TIM向上计数模式
	TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure); //根据指定的参数初始化TIMx的时间基数单位

	TIM_ITConfig(TIM3,TIM_IT_Update,ENABLE ); //使能指定的TIM3中断,允许更新中断

	//中断优先级NVIC设置
	NVIC_InitStructure.NVIC_IRQChannel = TIM3_IRQn;  //TIM3中断
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;  //先占优先级0级
//	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;  //从优先级3级
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE; //IRQ通道被使能
	NVIC_Init(&NVIC_InitStructure);  //初始化NVIC寄存器


	TIM_Cmd(TIM3, ENABLE);  //使能TIMx					 
}
//定时器3中断服务程序
void TIM3_IRQHandler(void)   //TIM3中断
{
//	if (TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET)  //检查TIM3更新中断发生与否
//	{
//		TIM_ClearITPendingBit(TIM3, TIM_IT_Update);  //清除TIMx更新中断标志 
//		if (Alarm_Flag)
//		{
//			static uint8_t a=0;
//			a++;
//			a %= 2;
//			LED(a);
//			BEEP(a);
//		}
//		else
//		{
//			LED_OFF;
//			BEEP_OFF;
//		}
//	}
}
// /*
// *	定时器2中断服务程序
// * 注意定时设置标志位
// */
// void TIM2_IRQHandler(void)
// {
// 	static uint16_t wireless_send_timer = 0;
// 	static uint16_t sensor_read_timer = 0;
// 	static uint16_t key_scan_timer = 0;
// 	if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET)
// 	{
// 		if(wireless_send_timer++ == WIRELESS_SEND_TIME) {wireless_send_timer = 0;wireless_send_flag = 1;}
// 		if(sensor_read_timer++ == SENSOR_READ_TIME) {sensor_read_timer = 0;sensor_read_flag = 1;}
// 		if(key_scan_timer++ == KEY_SCAN_TIME){key_scan_timer = 0; key->callback();}
// 		key->get_tick(1);
// 		TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
// 	}
// }
