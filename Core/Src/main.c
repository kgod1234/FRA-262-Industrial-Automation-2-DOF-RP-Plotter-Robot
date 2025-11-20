/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "arm_math.h"
#include "math.h"
#include "stdio.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define CPR        8192
#define HALF_CPR   (CPR/2)
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
DMA_HandleTypeDef hdma_adc1;

TIM_HandleTypeDef htim1;
TIM_HandleTypeDef htim2;
TIM_HandleTypeDef htim3;
TIM_HandleTypeDef htim5;

/* USER CODE BEGIN PV */
uint32_t QEIReadRaw;
uint32_t Deg;
float Rad;

uint32_t SetDeg;
float SetRad;

float RPM;
uint16_t power;
int16_t error;
arm_pid_instance_f32 PID_pos = {0};
arm_pid_instance_f32 PID_vel = {0};
float position = 0;
float setposition = 0;
float pos_feedback = 0;

float velocity = 0;
float setvelocity = 0;
float vel_feedback = 0;

float setvel = 0;

float global_KI = 0.00000036;
//float global_KI = 0;

uint32_t ADC_RawRead[1]={0};

typedef struct {
    float  p0;       // start position
    float  p1;       // end   position
    float  vmax;     // max velocity (positive)
    float  amax;     // max acceleration (positive)
    float  dir;      // +1 or -1
    // computed times/distances
    float  t_acc;    // time to accelerate to vmax
    float  t_flat;   // time at constant velocity
    float  t_total;  // total profile time
    float  dis_acc;    // distance covered during accel

    uint64_t t0_us;  // micros() at profile start
} TrapProfile;

TrapProfile trapizoid={0};

typedef struct
{
// for record New / Old value to calculate dx / dt
	uint32_t Position[2];
	uint64_t TimeStamp[2];
	float QEIPostion_1turn;
	float QEIAngularVelocity;
}	QEI_StructureTypeDef;
	QEI_StructureTypeDef QEIdata = {0};
uint64_t _micros = 0;
enum
{
	NEW,OLD
};


//trajectory
float pos = 0.0f;
float vel = 0.0f;

TrapProfile motor_profile;
int trajectory_active = 0;



/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_TIM3_Init(void);
static void MX_TIM5_Init(void);
static void MX_TIM1_Init(void);
static void MX_ADC1_Init(void);
static void MX_TIM2_Init(void);
/* USER CODE BEGIN PFP */
uint64_t micros();
void QEIEncoderPosVel_Update();
void Trapizoid_Set(TrapProfile *profile, float start, float end, float vmax, float amax);
void Trapizoid_Update(TrapProfile *profile, float *target_pos, float *target_vel);
void NewTrajectory(float target_position);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_TIM3_Init();
  MX_TIM5_Init();
  MX_TIM1_Init();
  MX_ADC1_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
  HAL_TIM_Encoder_Start(&htim5,TIM_CHANNEL_ALL);
  HAL_TIM_Base_Start_IT(&htim2);
  HAL_TIM_Base_Start(&htim1);
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_3);
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4);

  HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);
  HAL_ADC_Start_DMA(&hadc1, ADC_RawRead, 1);

  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0,1);
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1,1);

  PID_pos.Kp = 0.15;
  PID_pos.Ki = 0.00000001;
  PID_pos.Kd = 0;

  PID_vel.Kp = 0.18;
  PID_vel.Ki = 0.00000001;
  PID_vel.Kd = 0;



//  const uint32_t INNER_PERIOD_US = 100;   // 100 µs for velocity loop
//  const uint32_t OUTER_PERIOD_US = 1000;  // 1 ms for position loop

//
//  uint64_t timestamp_inner = micros();
//  uint64_t timestamp_outer = micros();

  arm_pid_init_f32(&PID_pos, 0);
//  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0,1);
//  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1,1);
  QEIdata.Position[OLD]   = __HAL_TIM_GET_COUNTER(&htim5);
  QEIdata.TimeStamp[OLD]  = micros();
  QEIdata.QEIAngularVelocity = 0.0f;



  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  static float last_setposition = 0;
	  if (trajectory_active == 0 && last_setposition != setposition) {
		  NewTrajectory(setposition);
		  last_setposition = setposition;
	  }

	  static uint64_t timestamp =0;
	  int64_t currentTime = micros();
	  if(currentTime > timestamp)
	  {
		  timestamp = currentTime + 1000;//us

		  QEIEncoderPosVel_Update();

		  Rad = QEIdata.QEIPostion_1turn * PI / 8192;
		  Deg = QEIdata.QEIPostion_1turn * 360 / 8192;
		  RPM = 60*QEIdata.QEIAngularVelocity/8192;

		  if(trajectory_active == 1) {
			  // Get current target position and velocity from profile
			  Trapizoid_Update(&motor_profile, &setposition, &setvelocity);
			  // Check if trajectory is complete
			  if(micros() - motor_profile.t0_us >= (motor_profile.t_total * 1000.0f)) {
				  trajectory_active = 0;
			  }
		  }

		  int32_t raw_err = (int32_t)pos - (int32_t)QEIdata.QEIPostion_1turn;
		  // wrap into (–HALF_CPR .. +HALF_CPR)
		  if (raw_err >  HALF_CPR) raw_err -= CPR;
		  if (raw_err < -HALF_CPR) raw_err += CPR;

		  error = raw_err;

		  if ((error <= 5 && error > 0 ) ||(error >= -5 && error < 0 ) || error == 0) {
			  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
			  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0);
			  PID_pos.Ki = 0;
			  pos_feedback = 0;
			  continue;
		  }
		  else{
			  PID_pos.Ki = global_KI;
			  pos_feedback = arm_pid_f32(&PID_pos, error);
		  }

		  if (pos_feedback > 0) {
			  // Forward rotation
			  if(pos_feedback > 199){
				  pos_feedback = 199;
				  PID_pos.Ki = 0;
			  }
			  else{
				  PID_pos.Ki = global_KI;
			  }
			  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
			  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, pos_feedback);
		  } else if (pos_feedback < 0) {
			  // Reverse rotation
			  if(pos_feedback < -199){
				  pos_feedback = -199;
				  PID_pos.Ki = 0;
			  }
			  else{
				  PID_pos.Ki = global_KI;
			  }
			  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, -pos_feedback);
			  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0);
		  }
		  else {
			  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
			  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0);
		  }
	  }

//	  Trapizoid_Set()

//	  if(currentTime - timestamp_outer > 1000)
//	  {
//		  timestamp_outer += 1000;//us
//
//		  QEIEncoderPosVel_Update();
////		  PulsePerSec = QEIdata.QEIAngularVelocity * PI / 8192;
//		  Rad = QEIdata.QEIAngularVelocity * 2 * PI / 8192;
//
//		  int32_t raw_err = (int32_t)setposition - (int32_t)QEIdata.QEIPostion_1turn;
//		  // wrap into (–HALF_CPR .. +HALF_CPR)
//		  if (raw_err >  HALF_CPR) raw_err -= CPR;
//		  if (raw_err < -HALF_CPR) raw_err += CPR;
//
//		  error = raw_err;
//		  if ((error <= 5 && error > 0 ) ||(error >= -5 && error < 0 ) || error == 0) {
//			  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
//			  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0);
//			  PID_pos.Ki = 0;
//			 vel_feedback = 0;
//			  continue;
//		  }
//		  else{
//			  PID_pos.Ki = global_KI;
//			  vel_feedback = arm_pid_f32(&PID_pos, setposition - QEIdata.QEIAngularVelocity);
//		  }
//
//		  if (vel_feedback > 0) {
//			  // Forward rotation
//			  if(vel_feedback > 199){
//				  vel_feedback = 199;
//				  PID_pos.Ki = 0;
//			  }
//			  else{
//				  PID_pos.Ki = global_KI;
//			  }
//			  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
//			  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, vel_feedback);
//		  } else if (vel_feedback < 0) {
//			  // Reverse rotation
//			  if(vel_feedback < -199){
//				  vel_feedback = -199;
//				  PID_pos.Ki = 0;
//			  }
//			  else{
//				  PID_pos.Ki = global_KI;
//			  }
//			  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, -vel_feedback);
//			  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0);
//		  }
//		  else {
//			  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
//			  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0);
//		  }
//	  }

  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV4;
  RCC_OscInitStruct.PLL.PLLN = 85;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_MultiModeTypeDef multimode = {0};
  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.GainCompensation = 0;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.ContinuousConvMode = ENABLE;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.DMAContinuousRequests = ENABLE;
  hadc1.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc1.Init.OversamplingMode = DISABLE;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure the ADC multi-mode
  */
  multimode.Mode = ADC_MODE_INDEPENDENT;
  if (HAL_ADCEx_MultiModeConfigChannel(&hadc1, &multimode) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_640CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 169;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 199;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterOutputTrigger2 = TIM_TRGO2_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_3) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_4) != HAL_OK)
  {
    Error_Handler();
  }
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.BreakFilter = 0;
  sBreakDeadTimeConfig.BreakAFMode = TIM_BREAK_AFMODE_INPUT;
  sBreakDeadTimeConfig.Break2State = TIM_BREAK2_DISABLE;
  sBreakDeadTimeConfig.Break2Polarity = TIM_BREAK2POLARITY_HIGH;
  sBreakDeadTimeConfig.Break2Filter = 0;
  sBreakDeadTimeConfig.Break2AFMode = TIM_BREAK_AFMODE_INPUT;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;
  if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */
  HAL_TIM_MspPostInit(&htim1);

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 0;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 4294967295;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

}

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_Encoder_InitTypeDef sConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 0;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 64511;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  sConfig.EncoderMode = TIM_ENCODERMODE_TI12;
  sConfig.IC1Polarity = TIM_ICPOLARITY_RISING;
  sConfig.IC1Selection = TIM_ICSELECTION_DIRECTTI;
  sConfig.IC1Prescaler = TIM_ICPSC_DIV1;
  sConfig.IC1Filter = 0;
  sConfig.IC2Polarity = TIM_ICPOLARITY_RISING;
  sConfig.IC2Selection = TIM_ICSELECTION_DIRECTTI;
  sConfig.IC2Prescaler = TIM_ICPSC_DIV1;
  sConfig.IC2Filter = 0;
  if (HAL_TIM_Encoder_Init(&htim3, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */

}

/**
  * @brief TIM5 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM5_Init(void)
{

  /* USER CODE BEGIN TIM5_Init 0 */

  /* USER CODE END TIM5_Init 0 */

  TIM_Encoder_InitTypeDef sConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM5_Init 1 */

  /* USER CODE END TIM5_Init 1 */
  htim5.Instance = TIM5;
  htim5.Init.Prescaler = 0;
  htim5.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim5.Init.Period = 4294967295;
  htim5.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim5.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  sConfig.EncoderMode = TIM_ENCODERMODE_TI12;
  sConfig.IC1Polarity = TIM_ICPOLARITY_RISING;
  sConfig.IC1Selection = TIM_ICSELECTION_DIRECTTI;
  sConfig.IC1Prescaler = TIM_ICPSC_DIV1;
  sConfig.IC1Filter = 0;
  sConfig.IC2Polarity = TIM_ICPOLARITY_RISING;
  sConfig.IC2Selection = TIM_ICSELECTION_DIRECTTI;
  sConfig.IC2Prescaler = TIM_ICPSC_DIV1;
  sConfig.IC2Filter = 0;
  if (HAL_TIM_Encoder_Init(&htim5, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim5, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM5_Init 2 */

  /* USER CODE END TIM5_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMAMUX1_CLK_ENABLE();
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel1_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel1_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
/* USER CODE BEGIN MX_GPIO_Init_1 */
/* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1|LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0|GPIO_PIN_1, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : PA1 LD2_Pin */
  GPIO_InitStruct.Pin = GPIO_PIN_1|LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : LPUART1_TX_Pin LPUART1_RX_Pin */
  GPIO_InitStruct.Pin = LPUART1_TX_Pin|LPUART1_RX_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF12_LPUART1;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : PB0 PB1 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

/* USER CODE BEGIN MX_GPIO_Init_2 */
/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if(htim == &htim2)
	{
		_micros += UINT32_MAX;
	}
}
uint64_t micros()
{
	return __HAL_TIM_GET_COUNTER(&htim2)+_micros;
}

void QEIEncoderPosVel_Update()
{
	//collect data
	QEIdata.TimeStamp[NEW] = micros();
	QEIdata.Position[NEW] = __HAL_TIM_GET_COUNTER(&htim5);
	//Postion 1 turn calculation
	QEIdata.QEIPostion_1turn = QEIdata.Position[NEW] % 8192;
	//calculate dx
	int32_t diffPosition = (int32_t)(QEIdata.Position[NEW] - QEIdata.Position[OLD]);
	//Handle Warp around
	if (diffPosition > (4294967295 / 2))
	diffPosition -= 4294967295;
	else if (diffPosition < -(4294967295 / 2))
	diffPosition += 4294967295;
	//calculate dt
	float diffTime = (QEIdata.TimeStamp[NEW]-QEIdata.TimeStamp[OLD]) * 0.000001;
	if(diffTime == 0) {return;}
	//calculate anglar velocity
	QEIdata.QEIAngularVelocity = ((float)diffPosition / diffTime) * PI/ 8192;

	//store value for next loop
	QEIdata.Position[OLD] = QEIdata.Position[NEW];
	QEIdata.TimeStamp[OLD]= QEIdata.TimeStamp[NEW];
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	if(GPIO_Pin == GPIO_PIN_13)
	{
		setposition = (float)ADC_RawRead[0]/4095.0 * 8192;
		SetRad = (float)ADC_RawRead[0] * PI / 4095;
	    SetDeg = (float)ADC_RawRead[0] * 360 / 4095;
	}
}

void Trapizoid_Set(TrapProfile *profile, float start, float end, float vmax, float amax){
	profile->p0 = start; profile->p1 = end; profile->vmax = fabsf(vmax); profile->amax = fabsf(amax);
	profile->dir = (end >= start) ? 1.0 : -1.0;
	float distance = fabsf(start-end);
	profile->t_acc = profile->vmax /profile->amax;
	profile->dis_acc = 0.5*profile->amax*(profile->t_acc*profile->t_acc);

	float acc_deacc = 2*profile->dis_acc;

	//if distance is far more than distance for accele then tra
	//Triangle
	if (acc_deacc >= distance){
		profile->t_flat = 0.0;
		profile->t_acc = sqrtf((2*distance/profile->amax)/2);
		profile->vmax = amax*profile->t_acc;
		profile->dis_acc = 0.5*profile->amax*(profile->t_acc*profile->t_acc);
	}
	//if distance is far more than distance for accele then tra
	//trapizoidal
	else{
		profile->t_flat = distance/profile->vmax;
	}
	profile->t_total = (2*profile->t_acc) + profile->t_flat;
	profile->t0_us = micros();

}

void Trapizoid_Update(TrapProfile *profile, float *target_pos, float *target_vel){
	uint64_t current_time = micros();
	float elapsed_time = (current_time - profile->t0_us)*0.001f;
	//clamping
	if(elapsed_time > profile->t_total){
	   elapsed_time = profile->t_total;
	}

//	float pos = 0.0f;
//	float vel = 0.0f;
	float acc = profile->amax;

	// Calculate position and velocity based on the trapezoidal profile phase
	// Acceleration phase
	if(elapsed_time <= profile->t_acc){
		pos = profile->p0 + 0.5f * acc * elapsed_time * elapsed_time;
		vel = acc * elapsed_time;
	}
	// Constant velocity phase
	else if(elapsed_time < (profile->t_acc + profile->t_flat)){
		//t1-t0
		 // Time since end of acceleration
		float t = elapsed_time - profile->t_acc;
		// Distance traveled in acceleration phase
		float acc_distance = 0.5f * acc * profile->t_acc * profile->t_acc;
		// s = s₀ + s_acc + v_max * t
		pos = profile->p0 + (acc_distance + profile->vmax * t);
		// v = v_max
		vel = profile->dir * profile->vmax;
	}
	// Deceleration phase
	else if(elapsed_time <= profile->t_total){
		// t2-t1-t0
		float t = elapsed_time - profile->t_acc - profile->t_flat;

		float acc_distance = 0.5f * acc * profile->t_acc * profile->t_acc;
		// Distance traveled during constant velocity phase
		float const_distance = profile->vmax * profile->t_flat;

		// Distance traveled during deceleration (s = ut + 0.5at²)
		// u = v_max, a = -a_max
		float decel_distance = profile->vmax * t - (0.5f * profile->amax * t * t);

		// Total position
		pos = profile->p0 + (profile->dir)*(acc_distance + const_distance + decel_distance);

		// v = v_max - at
		vel = (profile->dir)*(profile->vmax - profile->amax * t);
	}
	else{
		// Trajectory completed
		pos = profile->p1;
		vel = 0.0f;
	}

	// Update the target position and velocity
//	*target_pos = pos;
//	*target_vel = vel;
}

void NewTrajectory(float target_position){
	float start_position = QEIdata.QEIPostion_1turn;
	Trapizoid_Set(&motor_profile, start_position,target_position, 1.0, 0.4);
	arm_pid_reset_f32(&PID_pos);
	arm_pid_reset_f32(&PID_vel);
	trajectory_active = 1;
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
