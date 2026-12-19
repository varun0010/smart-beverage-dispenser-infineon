
/******************************************************************************
* File Name : va_task.c
*
* Description :
* DEEPCRAFT(TM) Voice Assistant Task handler with CM55-to-CM33 IPC
******************************************************************************/

#include "va_task.h"
#include "led_pwm.h"
#include "cybsp.h"
#include "mtb_ipc.h"
#include "voice_command_ipc.h"

/* RTOS includes */
#include "FreeRTOS.h"
#include "task.h"

#ifdef SHOW_MCPS
#include "profiler.h"
#endif

#include "retarget_io_init.h"

#ifdef ENABLE_VOICE_ID
#include "voice_id_task.h"
#endif

#include "app_logger.h"

/*****************************************************************************
 * Macros
 *****************************************************************************/

#define VA_TASK_STACK_SIZE             (1024)
#define VA_TASK_PRIORITY               (4)

#define VA_AUDIO_DATA_IN_BYTES         (320)
#define VA_QUEUE_SIZE                  (VA_AUDIO_DATA_IN_BYTES)
#define VA_QUEUE_ELEMENTS               (10)

#define COMMAND_STRING_SIZE             (250U)

#define CMD_TIMEOUT_SINGLE_CMD          (5000U)
#define CMD_TIMEOUT_MULTI_CMD           (20000U)

#define RUNNING_MODE                    (VA_MODE_WW_SINGLE_CMD)

#define NUM_AUDIO_CHANNELS             (1U)
#define PRINT_MCPS_COUNT                (100u)

/* IPC send timeout */
#define VOICE_IPC_TIMEOUT_US            (100000U)

/*****************************************************************************
 * Global Variables
 *****************************************************************************/

/* Breathing counter for the kit's blue LED */
static uint8_t breathing_counter;

/* Required by the audio-voice-core to build */
uint8_t bf_coeffs[1];
uint32_t bf_coeffs_total_len;

/* CM55-to-CM33 IPC sender */
static mtb_ipc_mbox_sender_t voice_sender;

/* Persistent payload placed in shared memory */
static voice_command_t voice_command_shared CY_SECTION_SHAREDMEM;

#ifdef SHOW_MCPS
uint32_t show_count = 0;
uint32_t cpu_cycle_sum = 0;
#endif

TaskHandle_t rtos_va_task;
QueueHandle_t va_queue_handle;

uint8_t ptt_control_flag = 0;
extern volatile uint8_t ptt_flag;

#ifdef ENABLE_VOICE_ID
extern volatile char voice_id_mode;
#endif

/*****************************************************************************
 * Function: Send detected command to CM33
 *****************************************************************************/

static void send_voice_command(va_data_t *va_data)
{
    cy_rslt_t result;
    int beverage;
    int quantity;

    if (va_data == NULL)
    {
        return;
    }

    /* Accept only DISPENSE intent */
    if (va_data->intent_index != VOICE_INTENT_DISPENSE)
    {
        app_log_print("IPC: Unsupported intent\r\n");
        return;
    }

    /* Expected variables:
       variable[0] = beverage
       variable[1] = quantity
    */
    if (va_data->num_var < 2)
    {
        app_log_print("IPC: Missing beverage or quantity\r\n");
        return;
    }

    beverage = va_data->variable[0].value;
    quantity = va_data->variable[1].value;

    /* Validate beverage */
    if ((beverage < BEVERAGE_WATER) ||
        (beverage > BEVERAGE_COFFEE))
    {
        app_log_print("IPC: Invalid beverage value\r\n");
        return;
    }

    /* Validate quantity */
    if (quantity <= 0)
    {
        app_log_print("IPC: Invalid quantity\r\n");
        return;
    }

    /* Fill persistent shared-memory payload */
    voice_command_shared.intent = VOICE_INTENT_DISPENSE;
    voice_command_shared.beverage = (uint32_t)beverage;
    voice_command_shared.quantity = (uint32_t)quantity;

    app_log_print("Sending command to CM33...\r\n");
    app_log_print("Beverage: %d, Quantity: %d\r\n",
                  beverage, quantity);

    result = mtb_ipc_mbox_sender_put(
        &voice_sender,
        &voice_command_shared,
        VOICE_IPC_TIMEOUT_US
    );

    if (result == CY_RSLT_SUCCESS)
    {
        app_log_print("IPC: Command sent successfully\r\n");
    }
    else
    {
        app_log_print("IPC: Command send failed: %lu\r\n",
                      (unsigned long)result);
    }
}

#ifdef USE_LED_DEMO

/*******************************************************************************
* Function Name: led_demo
*******************************************************************************/

static void led_demo(int intent, uint8_t brightness)
{
    switch (intent)
    {
        case LED_DEMO_INTENT_TurnOnLight:
            led_pwm_on(LED_PWM_GREEN_LED);
            break;

        case LED_DEMO_INTENT_TurnOffLight:
            led_pwm_off(LED_PWM_GREEN_LED);
            break;

        case LED_DEMO_INTENT_IncreaseBrightness:
            led_pwm_set_brightness(
                LED_PWM_GREEN_LED,
                LED_PWM_MAX_BRIGHTNESS);
            break;

        case LED_DEMO_INTENT_DecreaseBrightness:
            led_pwm_set_brightness(
                LED_PWM_GREEN_LED,
                LED_PWM_MIN_BRIGHTNESS);
            break;

        case LED_DEMO_INTENT_SetBrightness:
            led_pwm_set_brightness(LED_PWM_GREEN_LED, brightness);
            break;

        case LED_DEMO_INTENT_ToggleLight:
            led_pwm_toggle(LED_PWM_GREEN_LED);
            break;

        default:
            break;
    }
}
#endif

#ifdef SHOW_MCPS

/*******************************************************************************
* Function Name: print_mcps
*******************************************************************************/

static void print_mcps(void)
{
    cpu_cycle_sum += profiler_get_cycles();
    show_count++;

    if (show_count >= PRINT_MCPS_COUNT)
    {
        app_log_print("Voice Assistant Profiler: %u MCPS\r\n",
                      cpu_cycle_sum / 1000000);

        show_count = 0;
        cpu_cycle_sum = 0;
    }
}
#endif

/*******************************************************************************
* Function Name: print_voice_assistant_status
*******************************************************************************/

static void print_voice_assistant_status(
    cy_rslt_t result,
    va_event_t event,
    va_data_t *va_data)
{
    char command_text[COMMAND_STRING_SIZE] = {0};

    if (result == VA_RSLT_LICENSE_ERROR)
    {
        app_log_print("ERROR! Voice Assistant license expired!\r\n");
        handle_error();
    }
    else if (result != VA_RSLT_SUCCESS)
    {
        app_log_print(
            "Error! voice_assistant_process!! Error code=%d\r\n",
            result);
    }
    else
    {
        if (event == VA_EVENT_WW_DETECTED)
        {
            if (RUNNING_MODE != VA_MODE_WW_ONLY)
            {
                breathing_counter = LED_PWM_MIN_BRIGHTNESS;
            }

            app_log_print("Wake-word detected!\r\n");

#ifdef ENABLE_VOICE_ID
            if (get_enrolled_users() != 0)
            {
                voice_id_mode = IFX_VOICE_ID_VERIFY;
                app_log_print(
                    "Say a command \r\nVoice ID verification in progress ...\n\r");
            }
            else
            {
                app_log_print(
                    "Say a command \r\nNo user enrolled for Voice ID \r\n");
            }
#endif
        }
        else if (event == VA_EVENT_CMD_TIMEOUT)
        {
            if (RUNNING_MODE != VA_MODE_CMD_ONLY)
            {
                breathing_counter = 0;
                ptt_flag = 0;
                ptt_control_flag = 0;

                app_log_print("Command Timeout!\r\n");
            }
        }
        else if (event == VA_EVENT_CMD_SILENCE_TIMEOUT)
        {
            if ((RUNNING_MODE != VA_MODE_WW_MULTI_CMD) &&
                (RUNNING_MODE != VA_MODE_CMD_ONLY))
            {
                breathing_counter = 0;
                ptt_flag = 0;
                ptt_control_flag = 0;

                app_log_print("Pre Silence Timeout!\r\n");
            }
        }
        else if (event == VA_EVENT_CMD_DETECTED)
        {
            if (RUNNING_MODE == VA_MODE_WW_SINGLE_CMD)
            {
                breathing_counter = 0;
            }

            app_log_print("Command detected: ");

            if (CY_RSLT_SUCCESS ==
                voice_assistant_get_command(command_text))
            {
                app_log_print("%s\r\n\r\n", command_text);
            }

            if (va_data == NULL)
            {
                return;
            }

            app_log_print(
                "Intent name: %s\r\n",
                MTB_NLU_INTENT_NAME_LIST(PROJECT_PREFIX)
                    [va_data->intent_index]);

            if (va_data->num_var != 0)
            {
                app_log_print("Variable values: ");

                for (int i = 0; i < va_data->num_var; i++)
                {
                    if (va_data->variable[i].unit_idx < 0)
                    {
                        app_log_print(
                            "%s ",
                            MTB_NLU_VARIABLE_PHRASE_LIST(PROJECT_PREFIX)
                                [va_data->variable[i].value]);
                    }
                    else
                    {
                        app_log_print(
                            "%d ",
                            va_data->variable[i].value);
                    }
                }

                app_log_print("\n\rVariable units : ");

                for (int i = 0; i < va_data->num_var; i++)
                {
                    if (va_data->variable[i].unit_idx < 0)
                    {
                        app_log_print("---");
                    }
                    else
                    {
                        app_log_print(
                            "%s",
                            MTB_NLU_UNIT_PHRASE_LIST(PROJECT_PREFIX)
                                [va_data->variable[i].unit_idx]);
                    }
                }

                app_log_print("\n\r");
            }

            app_log_print("\n\r");

            /* Send recognized DISPENSE command to CM33 */
            send_voice_command(va_data);

            ptt_flag = 0;
            ptt_control_flag = 0;
        }
    }

    /* Update the Green LED state */
    if (breathing_counter == 0)
    {
        led_pwm_set_brightness(
            LED_PWM_BLUE_LED,
            LED_PWM_MAX_BRIGHTNESS);

        led_pwm_on(LED_PWM_BLUE_LED);
    }
    else
    {
        breathing_counter++;
        breathing_counter++;

        if (breathing_counter >= (2 * LED_PWM_MAX_BRIGHTNESS))
        {
            breathing_counter = LED_PWM_MIN_BRIGHTNESS;
        }

        led_pwm_set_brightness(
            LED_PWM_BLUE_LED,
            abs(((int)(breathing_counter - LED_PWM_MAX_BRIGHTNESS))));
    }
}

/*******************************************************************************
* Function Name: voice_assistant_infer
*******************************************************************************/

void voice_assistant_infer(int16_t *audio_frame)
{
#ifdef ENABLE_VOICE_ID
    if (voice_id_mode != IFX_VOICE_ID_ENROLL)
    {
#endif

        if ((ptt_flag == 1) && (ptt_control_flag == 0))
        {
            app_log_print(
                "Push to Talk Button detected! Say a command!\r\n\r\n");

            voice_assistant_change_state(VA_RUN_CMD);
            ptt_control_flag = 1;
        }

#ifdef SHOW_MCPS
        profiler_start();
#endif

        run_voice_assistant_process(audio_frame);

#ifdef SHOW_MCPS
        profiler_stop();
        print_mcps();
#endif

#ifdef ENABLE_VOICE_ID
    }
#endif
}

/*******************************************************************************
* Function Name: run_voice_assistant_process
*******************************************************************************/

void run_voice_assistant_process(int16_t *audio_frame)
{
    va_rslt_t va_result;
    va_data_t va_data;
    va_event_t va_event;

    va_result = voice_assistant_process(
        audio_frame,
        &va_event,
        &va_data);

    print_voice_assistant_status(
        va_result,
        va_event,
        &va_data);

#ifdef USE_LED_DEMO
    if (va_event == VA_EVENT_CMD_DETECTED)
    {
        led_demo(
            va_data.intent_index,
            va_data.variable[0].value);
    }
#endif
}

/*******************************************************************************
* Function Name: voice_assistant_task_init
*******************************************************************************/

void voice_assistant_task_init(void)
{
    va_rslt_t va_result;
    cy_rslt_t ipc_result;

    /* Initialize CM55 IPC sender.
       CM33 receiver is initialized before CM55 is booted. */
    ipc_result = mtb_ipc_mbox_sender_get_handle(
        &cybsp_cm55_ipc_instance,
        &voice_sender,
        VOICE_IPC_MAILBOX_INDEX);

    if (ipc_result != CY_RSLT_SUCCESS)
    {
        app_log_print(
            "IPC sender initialization failed: %lu\r\n",
            (unsigned long)ipc_result);

        CY_ASSERT(0);
    }
    else
    {
        app_log_print("IPC sender initialized\r\n");
    }

    /* Initialize the voice assistant */
    va_result = voice_assistant_init(RUNNING_MODE);

    if (va_result != VA_RSLT_SUCCESS)
    {
        app_log_print(
            "Error initializing the voice assistant. Error code=%d\r\n",
            va_result);

        handle_error();
    }
    else
    {
        app_log_print("Voice Assistant initialized!\r\n\r\n");
    }

    /* Set the command timeout based on running mode */
    if (RUNNING_MODE == VA_MODE_WW_SINGLE_CMD)
    {
        va_result =
            voice_assistant_set_command_timeout(CMD_TIMEOUT_SINGLE_CMD);
    }
    else if (RUNNING_MODE == VA_MODE_WW_MULTI_CMD)
    {
        va_result =
            voice_assistant_set_command_timeout(CMD_TIMEOUT_MULTI_CMD);
    }
    else if (RUNNING_MODE == VA_MODE_CMD_ONLY)
    {
        va_result =
            voice_assistant_set_command_timeout(CY_NLU_COMMAND_TIMEOUT_MAX);
    }

    if (va_result != VA_RSLT_SUCCESS)
    {
        app_log_print(
            "Error setting timeout value. Error code=%d\r\n",
            va_result);

        handle_error();
    }

    /* Set the initial breathing counter value */
    if (RUNNING_MODE == VA_MODE_CMD_ONLY)
    {
        breathing_counter = LED_PWM_MIN_BRIGHTNESS;
    }
    else
    {
        breathing_counter = 0;
    }

    /* Initialize the LED PWM driver */
    led_pwm_init();

#ifdef USE_LED_DEMO
    app_log_print("Wake word: Okay Infineon \n\n\r");
    app_log_print("Example: Okay Infineon <switch on the light>\n\n\r");
    app_log_print("Commands: \r\n");
    app_log_print("1. Turn/Switch on the light \r\n");
    app_log_print("2. Turn/Switch off the light \r\n");
    app_log_print("3. Enable/Disable the light \r\n");
    app_log_print("4. Increase/Decrease the brightness \r\n");
    app_log_print("5. Make the light brighter/dimmer \r\n");
    app_log_print("6. Set/Adjust the brightness to <numbers 1 to 10> \r\n");
    app_log_print("7. Dim light to <numbers 1 to 10> \r\n");
    app_log_print("8. Flip/Toggle the light \r\n");
    app_log_print("9. Change the light state \r\n\r\n");
#else
    if ((RUNNING_MODE == VA_MODE_WW_SINGLE_CMD) ||
        (RUNNING_MODE == VA_MODE_WW_MULTI_CMD))
    {
        app_log_print(
            "Say the wake-word \"%s\" followed by a command.\n\r\n\r",
            MTB_WWD_NLU_CONFIG_WAKE_WORD_STR(PROJECT_PREFIX)[0]);
    }
    else if (RUNNING_MODE == VA_MODE_WW_ONLY)
    {
        app_log_print(
            "\n\rSay the wake-word \"%s\".\n\r\n\r",
            MTB_WWD_NLU_CONFIG_WAKE_WORD_STR(PROJECT_PREFIX)[0]);
    }
    else if (RUNNING_MODE == VA_MODE_CMD_ONLY)
    {
        app_log_print("\n\rSay a command.\n\r");
    }
#endif

    app_log_print("Note:\r\n");
    app_log_print(
        "a. BLUE User LED will be solid ON --> indicating waiting for wake word \r\n");

    if (RUNNING_MODE != VA_MODE_WW_ONLY)
    {
        app_log_print(
            "b. On successful wake word detection BLUE User LED will start breathing, indicating waiting for command\r\n");

        app_log_print(
            "c. After successful command detection and execution BLUE User LED will be solid again indicating step (a) \r\n");

        app_log_print(
            "d. In case of timeout or silence after wake word detection BLUE User LED will be solid again indicating step (a) \r\n");

#ifndef ENABLE_VOICE_ID
        app_log_print(
            "e. For Push To Talk (PTT), Press USER BTN1 to skip Wake Word \r\n");
#else
        app_log_print(
            "e. For Push To Talk (PTT), Press and hold USER BTN1, release after UART notification to skip Wake Word \r\n");
#endif
    }

    app_log_print("\n\r");

#ifndef USE_AUDIO_ENHANCEMENT
    BaseType_t rtos_task_status;

    rtos_task_status = xTaskCreate(
        voice_assistant_task,
        "voice_assistant_task",
        VA_TASK_STACK_SIZE,
        NULL,
        VA_TASK_PRIORITY,
        &rtos_va_task);

    if (pdPASS != rtos_task_status)
    {
        app_log_print("Voice Assistant task creation failed \r\n");
        CY_ASSERT(0);
    }

    va_queue_handle = xQueueCreate(
        VA_QUEUE_ELEMENTS,
        VA_QUEUE_SIZE);

    if (va_queue_handle == NULL)
    {
        app_log_print(
            "Voice Assistant queue initialization failed \r\n");

        CY_ASSERT(0);
    }
#endif
}

/*******************************************************************************
* Function Name: voice_assistant_task
*******************************************************************************/

void voice_assistant_task(void *arg)
{
    char va_audio_data[VA_QUEUE_SIZE] = {0};

    while (1)
    {
        memset(va_audio_data, 0, VA_QUEUE_SIZE);

        if (pdTRUE == xQueueReceive(
                          va_queue_handle,
                          (void *)va_audio_data,
                          portMAX_DELAY))
        {
            voice_assistant_infer((int16_t *)va_audio_data);
        }
    }
}

/* [] END OF FILE */
