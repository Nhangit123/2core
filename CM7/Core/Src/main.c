/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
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
#include "i2c.h"
#include "openamp.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "D6T.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#ifndef HSEM_ID_0
#define HSEM_ID_0 (0U) /* HW semaphore 0*/
#endif
#define D6T_SLAVE_ADDR 0x14  // 7-bit address of the sensor
#define D6T_READ_ADDR  0x15
#define D6T_ADDR 0x0A << 1  // �?ịa chỉ I2C 7 bit (phải dịch trái 1 bit để phù hợp với HAL)
#define D6T_CMD 0x4C  // Lệnh cho cảm biến D6T
#define N_ROW 4
#define N_PIXEL (4 * 4)
#define N_READ ((N_PIXEL + 1) * 2 + 1)
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MPU_Config(void);
/* USER CODE BEGIN PFP */






//code xử lý dữ liệu cảm biến không quan trọng trong truyền nhận
int16_t conv8us_s16_le(uint8_t* buf, int n) {
    uint16_t ret;
    ret = (uint16_t)buf[n];
    ret += ((uint16_t)buf[n + 1]) << 8;
    return (int16_t)ret;
}






//tên của service
 #define RPMSG_CHAN_NAME   "openamp_test"
 
	uint32_t message = 1;
	static volatile int service_created;
	static volatile int message_received;
	volatile unsigned int received_data;
	static struct rpmsg_endpoint rp_endpoint;

	//call khi nhận dữ liệu
	static int rpmsg_recv_callback(struct rpmsg_endpoint *ept, void *data, size_t len, uint32_t src, void *priv)
	{
	received_data = *((unsigned int *) data);
		message_received= 1;	
	}

	//cm7 là master trong ví dụ không nhận dữ liệu nên không cần hàm này
	unsigned int receive_message(void);

	//call khi service bị hủy
	void service_destroy_cb(struct rpmsg_endpoint *ept)
	{
		service_created=0;
	}
	

	//call khi service mới được tạo
	void new_service_cb(struct rpmsg_device_ *rdev, const char *name, uint32_t dest)
	{
		OPENAMP_create_endpoint(&rp_endpoint, name ,dest, rpmsg_recv_callback, service_destroy_cb);
		service_created=1;
	}
	


	uint8_t rbuf[N_READ];
	double ptat;
	double pix_data[N_PIXEL];

	//tính crc của cảm biến
	uint8_t calc_crc(uint8_t data) {
	    int index;
	    uint8_t temp;
	    for (index = 0; index < 8; index++) {
	        temp = data;
	        data <<= 1;
	        if (temp & 0x80) { data ^= 0x07; }
	    }
	    return data;
	}

	bool D6T_checkPEC(uint8_t buf[], int n) {
	    int i;
	    uint8_t crc = calc_crc((D6T_ADDR << 1) | 1);  // �?ịa chỉ đ�?c I2C (8 bit)
	    for (i = 0; i < n; i++) {
	        crc = calc_crc(buf[i] ^ crc);
	    }
	    bool ret = crc != buf[n];
	    if (ret) {
	        printf("PEC check failed: %X (cal) vs %X (get)\n", crc, buf[n]);
	    }
	    return ret;
	}


/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
HAL_StatusTypeDef rettx,retrx;
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */
/* USER CODE BEGIN Boot_Mode_Sequence_0 */
  int32_t timeout;
/* USER CODE END Boot_Mode_Sequence_0 */

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

  /* Enable the CPU Cache */

  /* Enable I-Cache---------------------------------------------------------*/
  SCB_EnableICache();

  /* Enable D-Cache---------------------------------------------------------*/
  SCB_EnableDCache();

/* USER CODE BEGIN Boot_Mode_Sequence_1 */
  /* Wait until CPU2 boots and enters in stop mode or timeout*/
  timeout = 0xFFFF;
  while((__HAL_RCC_GET_FLAG(RCC_FLAG_D2CKRDY) != RESET) && (timeout-- > 0));
  if ( timeout < 0 )
  {
  Error_Handler();
  }
/* USER CODE END Boot_Mode_Sequence_1 */
  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();
/* USER CODE BEGIN Boot_Mode_Sequence_2 */
/* When system initialization is finished, Cortex-M7 will release Cortex-M4 by means of
HSEM notification */
/*HW semaphore Clock enable*/
__HAL_RCC_HSEM_CLK_ENABLE();
/*Take HSEM */
HAL_HSEM_FastTake(HSEM_ID_0);
/*Release HSEM in order to notify the CPU2(CM4)*/
HAL_HSEM_Release(HSEM_ID_0,0);
/* wait until CPU2 wakes up from stop mode */
timeout = 0xFFFF;
while((__HAL_RCC_GET_FLAG(RCC_FLAG_D2CKRDY) == RESET) && (timeout-- > 0));
if ( timeout < 0 )
{
Error_Handler();
}
/* USER CODE END Boot_Mode_Sequence_2 */

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  while (1)
  {
    /* USER CODE END WHILE */
	  /* USER CODE END WHILE */
		   int16_t itemp ;

			 	      // Đọc dữ liệu từ cảm biến qua I2C

			 	   uint8_t cmd=0x4C;
			 	   memset(rbuf, 0, N_READ);

					#define D6T_SLAVE_ADDR 0x14
					#define D6T_READ_ADDR  0x15


    /* USER CODE BEGIN 3 */

	     int32_t status   ;
	     //tạo mailbox
	     MAILBOX_Init();

	     //tạo endpoint
	     rpmsg_init_ept(&rp_endpoint, RPMSG_CHAN_NAME, RPMSG_ADDR_ANY, RPMSG_ADDR_ANY,NULL,NULL);
	     if (MX_OPENAMP_Init(RPMSG_MASTER, new_service_cb) !=  HAL_OK){
	     	 Error_Handler();
	     }
	     //chờ endpoint tạo xong
	     OPENAMP_Wait_EndPointready(&rp_endpoint);
	     while(1){
	    	 //đọc data từ cảm biến
	    	  HAL_I2C_Master_Transmit(&hi2c1, D6T_SLAVE_ADDR, &cmd, 1, 10);
	    				 	   HAL_Delay(1);
	    				 	    HAL_I2C_Master_Receive(&hi2c1, D6T_SLAVE_ADDR, rbuf, N_READ, 35);



	    				 	  D6T_checkPEC(rbuf, N_READ - 1);
	    				 	 	      uint32_t pix_data[16];
	    				 	 	       //Chuyển đổi dữ liệu nhiệt độ
	    				 	 	      ptat = (double)conv8us_s16_le(rbuf, 0)/10.0 ;
	    				 	 	      for (int i = 0; i < N_PIXEL; i++){
	    				 	 	         itemp = conv8us_s16_le(rbuf, 2 + 2 * i);
	    				 	 	          pix_data[i] = (double)itemp ;
	    				 	 	      }
	    				 	 	      uint32_t message[16];
	    				 	 	      for (int i = 0; i < N_PIXEL; i++){
	    				 	 	     	          message[i] = pix_data[i] ;
	    				 	 	     	      }
	    				 	 	    HAL_Delay(1);
	    			//gửi data qua cm4
	    	 status = OPENAMP_send(&rp_endpoint, &message, sizeof(message));
	    		     if( status < 0)
	    		     {
	    		     	Error_Handler();
	    		     }
	    		     HAL_Delay(500);
	    	     }


  /* USER CODE END 3 */
}
// chờ data từ slave(cm4)
  while(service_created)
  {
  	OPENAMP_check_for_message ();
  }
  OPENAMP_DeInit();
}
/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_DIRECT_SMPS_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 19;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_3;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOMEDIUM;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x38000000;
  MPU_InitStruct.Size = MPU_REGION_SIZE_64KB;
  MPU_InitStruct.SubRegionDisable = 0x0;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_FULL_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_ENABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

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
