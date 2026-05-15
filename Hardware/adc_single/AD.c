#include "AD.h"

uint16_t AD_Value;	    //AD转换结果存储变量（PA1单通道）

/**
  * 函    数：AD初始化(PA1单通道)
  * 参    数：无
  * 返 回 值：无
  */
void AD_Init(void)
{
	//开启时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);	//ADC1时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);	//GPIOA时钟
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);		//DMA1时钟
	
	//设置ADC时钟 72MHz/6=12MHz
	RCC_ADCCLKConfig(RCC_PCLK2_Div6);					
	
	//GPIO初始化(PA1模拟输入)
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;			
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);				
	
	//ADC通道配置(通道1，序列1，采样时间55.5周期)
	ADC_RegularChannelConfig(ADC1, ADC_Channel_1, 1, ADC_SampleTime_55Cycles5);	
	
	//ADC初始化
	ADC_InitTypeDef ADC_InitStructure;											
	ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;		//独立模式
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;	//右对齐
	ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;	//软件触发
	ADC_InitStructure.ADC_ContinuousConvMode = ENABLE;		//连续转换使能
	ADC_InitStructure.ADC_ScanConvMode = DISABLE;			//单通道关闭扫描
	ADC_InitStructure.ADC_NbrOfChannel = 1;					//通道数=1
	ADC_Init(ADC1, &ADC_InitStructure);						
	
	//DMA初始化
	DMA_InitTypeDef DMA_InitStructure;											
	DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&ADC1->DR;	//外设基地址(ADC数据寄存器)
	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;	//半字(16位)
	DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;	//外设地址不自增
	DMA_InitStructure.DMA_MemoryBaseAddr = (uint32_t)&AD_Value;		//存储地址(AD_Value变量)
	DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;	//半字(16位)
	DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Disable;		//存储地址不自增
	DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralSRC;			//外设到存储器
	DMA_InitStructure.DMA_BufferSize = 1;						//传输数量=1
	DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;				//循环模式
	DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;				//关闭存储器到存储器
	DMA_InitStructure.DMA_Priority = DMA_Priority_Medium;		//中等优先级
	DMA_Init(DMA1_Channel1, &DMA_InitStructure);				
	
	//使能DMA和ADC
	DMA_Cmd(DMA1_Channel1, ENABLE);			
	ADC_DMACmd(ADC1, ENABLE);				
	ADC_Cmd(ADC1, ENABLE);					
	
	//ADC校准
	ADC_ResetCalibration(ADC1);				
	while (ADC_GetResetCalibrationStatus(ADC1) == SET);
	ADC_StartCalibration(ADC1);
	while (ADC_GetCalibrationStatus(ADC1) == SET);
	
	//软件触发ADC开始连续转换
	ADC_SoftwareStartConvCmd(ADC1, ENABLE);	
}
