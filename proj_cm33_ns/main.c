
/*******************************************************************************
* CM33 Non-Secure Application
* Smart Beverage Dispenser
* FreeRTOS Task-Based Architecture with IPC Communication
*******************************************************************************/

#include "cybsp.h"
#include "cy_retarget_io.h"
#include "mtb_ipc.h"
#include "mtb_hal_uart_impl.h"
#include "../voice_command_ipc.h"

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

/*******************************************************************************
* UART Configuration
*******************************************************************************/

static mtb_hal_uart_t debug_uart;
static cy_stc_scb_uart_context_t debug_uart_context;

/*******************************************************************************
* CM55 Boot Configuration
*******************************************************************************/

#define CM55_BOOT_WAIT_TIME_USEC (10U)

#define CM55_APP_BOOT_ADDR \
    (CYMEM_CM33_0_m55_nvm_START + CYBSP_MCUBOOT_HEADER_SIZE)

/*******************************************************************************
* IPC Configuration
*******************************************************************************/

static mtb_ipc_mbox_receiver_t voice_receiver;
static mtb_ipc_mbox_data_t *voice_mbox_data;

static const mtb_ipc_mbox_config_t voice_mbox_config =
{
    .mailbox_idx = VOICE_IPC_MAILBOX_INDEX,
    .read_semaphore_num = VOICE_IPC_READ_SEMAPHORE,
    .write_semaphore_num = VOICE_IPC_WRITE_SEMAPHORE
};

/*******************************************************************************
* FreeRTOS Queue
*******************************************************************************/

#define VOICE_COMMAND_QUEUE_LENGTH (5U)

static QueueHandle_t voice_command_queue;

/*******************************************************************************
* Error Counters
* Updated by IPC task and reported by Control task.
*******************************************************************************/

static volatile uint32_t ipc_receive_error_count = 0U;
static volatile uint32_t ipc_queue_full_count = 0U;

/*******************************************************************************
* Task Declarations
*******************************************************************************/

static void ipc_receiver_task(void *arg);
static void control_task(void *arg);

/*******************************************************************************
* IPC Receiver Task
*
* Receives commands from CM55 through IPC mailbox.
* Copies the received command into a FreeRTOS queue.
*
* No UART printing is performed in this high-priority task.
*******************************************************************************/

static void ipc_receiver_task(void *arg)
{
    cy_rslt_t result;
    void *payload;
    voice_command_t received_command;

    (void)arg;

    while (1)
    {
        payload = NULL;

        result = mtb_ipc_mbox_receiver_get(
            &voice_receiver,
            &payload,
            MTB_IPC_NEVER_TIMEOUT
        );

        if ((CY_RSLT_SUCCESS == result) && (payload != NULL))
        {
            /* Copy command from IPC mailbox memory */
            received_command = *((voice_command_t *)payload);

            /* Forward command to Control task */
            if (xQueueSend(
                    voice_command_queue,
                    &received_command,
                    0U) != pdPASS)
            {
                /* Record queue overflow without UART output */
                ipc_queue_full_count++;
            }
        }
        else
        {
            /* Record IPC error without UART output */
            ipc_receive_error_count++;

            /* Avoid continuously retrying if IPC returns an error */
            vTaskDelay(pdMS_TO_TICKS(10U));
        }
    }
}

/*******************************************************************************
* Control Task
*
* Processes received commands.
* Handles all UART output and command decision logic.
*******************************************************************************/

static void control_task(void *arg)
{
    voice_command_t received_command;

    uint32_t reported_ipc_errors = 0U;
    uint32_t reported_queue_errors = 0U;

    (void)arg;

    printf("Control Task started.\r\n");

    while (1)
    {
        /*
         * Wait for a command.
         * A timeout allows this task to periodically check error counters.
         */
        if (xQueueReceive(
                voice_command_queue,
                &received_command,
                pdMS_TO_TICKS(100U)) == pdPASS)
        {
            printf("\r\n========== DISPENSER ==========\r\n");

            if (received_command.intent == VOICE_INTENT_DISPENSE)
            {
                /* Identify beverage */
                if (received_command.beverage == BEVERAGE_WATER)
                {
                    printf("Beverage: Water\r\n");
                }
                else if (received_command.beverage == BEVERAGE_JUICE)
                {
                    printf("Beverage: Juice\r\n");
                }
                else if (received_command.beverage == BEVERAGE_COFFEE)
                {
                    printf("Beverage: Coffee\r\n");
                }
                else
                {
                    printf("Beverage: Unknown\r\n");
                }

                /* Display requested quantity */
                printf("Requested quantity: %lu mL\r\n",
                       (unsigned long)received_command.quantity);

                /*
                 * Current implementation is simulation only.
                 * Actual sensor and actuator integration is future work.
                 */
                printf("Dispensing completed (SIMULATION).\r\n");
            }
            else
            {
                printf("Unknown voice intent received.\r\n");
            }

            printf("===============================\r\n");
        }

        /* Report IPC errors from the lower-level receiver task */
        if (ipc_receive_error_count != reported_ipc_errors)
        {
            printf("IPC receive errors: %lu\r\n",
                   (unsigned long)ipc_receive_error_count);

            reported_ipc_errors = ipc_receive_error_count;
        }

        /* Report queue overflow from the receiver task */
        if (ipc_queue_full_count != reported_queue_errors)
        {
            printf("Commands dropped due to queue full: %lu\r\n",
                   (unsigned long)ipc_queue_full_count);

            reported_queue_errors = ipc_queue_full_count;
        }
    }
}

/*******************************************************************************
* Main Application
*******************************************************************************/

int main(void)
{
    cy_rslt_t result;

    /***************************************************************************
    * Initialize BSP
    ***************************************************************************/

    result = cybsp_init();

    if (CY_RSLT_SUCCESS != result)
    {
        CY_ASSERT(0);
    }

    __enable_irq();

    /***************************************************************************
    * Initialize Debug UART
    ***************************************************************************/

    result = mtb_hal_uart_setup(
        &debug_uart,
        &CYBSP_DEBUG_UART_hal_config,
        &debug_uart_context,
        NULL
    );

    if (CY_RSLT_SUCCESS != result)
    {
        CY_ASSERT(0);
    }

    result = cy_retarget_io_init(&debug_uart);

    if (CY_RSLT_SUCCESS != result)
    {
        CY_ASSERT(0);
    }

    printf("\r\n");
    printf("CM33 NS: Smart Beverage Dispenser\r\n");
    printf("Initializing IPC receiver...\r\n");

    /***************************************************************************
    * Initialize IPC Receiver
    ***************************************************************************/

    MTB_IPC_MBOX_DATA_ALLOC(voice_mbox_data);

    result = mtb_ipc_mbox_receiver_init(
        &cybsp_cm33_ipc_instance,
        &voice_receiver,
        voice_mbox_data,
        &voice_mbox_config
    );

    if (CY_RSLT_SUCCESS != result)
    {
        CY_ASSERT(0);
    }

    printf("IPC receiver initialized successfully.\r\n");

    /***************************************************************************
    * Create FreeRTOS Command Queue
    ***************************************************************************/

    voice_command_queue = xQueueCreate(
        VOICE_COMMAND_QUEUE_LENGTH,
        sizeof(voice_command_t)
    );

    if (voice_command_queue == NULL)
    {
        printf("Failed to create command queue.\r\n");
        CY_ASSERT(0);
    }

    /***************************************************************************
    * Create IPC Receiver Task
    ***************************************************************************/

    if (xTaskCreate(
            ipc_receiver_task,
            "IPC_Receiver",
            512U,
            NULL,
            5U,
            NULL) != pdPASS)
    {
        printf("Failed to create IPC Receiver Task.\r\n");
        CY_ASSERT(0);
    }

    /***************************************************************************
    * Create Control Task
    ***************************************************************************/

    if (xTaskCreate(
            control_task,
            "Control",
            512U,
            NULL,
            3U,
            NULL) != pdPASS)
    {
        printf("Failed to create Control Task.\r\n");
        CY_ASSERT(0);
    }

    printf("FreeRTOS tasks created successfully.\r\n");

    /***************************************************************************
    * Start CM55 Core
    ***************************************************************************/

    Cy_SysEnableCM55(
        MXCM55,
        CM55_APP_BOOT_ADDR,
        CM55_BOOT_WAIT_TIME_USEC
    );

    printf("CM55 core started.\r\n");
    printf("Starting FreeRTOS scheduler...\r\n");

    /***************************************************************************
    * Start FreeRTOS Scheduler
    ***************************************************************************/

    vTaskStartScheduler();

    /* Scheduler should never return */
    CY_ASSERT(0);

    return 0;
}

/* [] END OF FILE */
