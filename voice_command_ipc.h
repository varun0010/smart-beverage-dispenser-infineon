#ifndef VOICE_COMMAND_IPC_H
#define VOICE_COMMAND_IPC_H

#include <stdint.h>

/* IPC mailbox configuration */
#define VOICE_IPC_MAILBOX_INDEX       (1U)
#define VOICE_IPC_READ_SEMAPHORE      (6U)
#define VOICE_IPC_WRITE_SEMAPHORE     (7U)

/* DEEPCRAFT intent identifiers */
#define VOICE_INTENT_DISPENSE         (0U)

/* Beverage identifiers */
#define BEVERAGE_WATER                (0U)
#define BEVERAGE_JUICE                (1U)
#define BEVERAGE_COFFEE               (2U)

/* Command transferred from CM55 to CM33_NS */
typedef struct
{
    uint32_t intent;
    uint32_t beverage;
    uint32_t quantity;
} voice_command_t;

#endif /* VOICE_COMMAND_IPC_H */
