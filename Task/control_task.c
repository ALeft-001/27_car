#include "main.h"
#include "cmsis_os2.h"
#include "chassis.h"
#include "electromotor.h"

/* Bench test: lift and secure the wheel before powering or resetting the MCU.
 * Set ENABLE to 0 to restore the original chassis control loop.
 * Change direction only with motor power disconnected, then rebuild/reflash.
 * This is fixed-duty open-loop drive, NOT constant-speed feedback control.
 */
#define LEFT_REAR_TEST_ENABLE         1
#define LEFT_REAR_TEST_DIRECTION      1       /* Only +1 or -1. */
#define LEFT_REAR_TEST_DUTY           150     /* 0..1000; 150 = 15%. */
#define LEFT_REAR_TEST_START_DELAY_MS 1000U
#define LEFT_REAR_TEST_MOTOR_ID       2U      /* M3: PE13 / PF6. */

#if LEFT_REAR_TEST_ENABLE
#if (LEFT_REAR_TEST_DIRECTION != 1) && (LEFT_REAR_TEST_DIRECTION != -1)
#error "LEFT_REAR_TEST_DIRECTION must be +1 or -1"
#endif
#if (LEFT_REAR_TEST_DUTY < 0) || (LEFT_REAR_TEST_DUTY > PWM_DUTY_MAX)
#error "LEFT_REAR_TEST_DUTY must be between 0 and PWM_DUTY_MAX"
#endif
#endif

void Task_Control(void)
{
#if LEFT_REAR_TEST_ENABLE
    uint8_t i;
    uint32_t tick_hz = osKernelGetTickFreq();

    /* EM_Init() has already started the PWM timers with zero compare values.
     * Keep all outputs off during the startup delay. No command is required:
     * EVERY power-on/reset starts this test automatically after the delay.
     */
    EM_Stop();
    osDelay((tick_hz * LEFT_REAR_TEST_START_DELAY_MS + 999U) / 1000U);

    for (;;)
    {
        /* Do not call Chassis_Update/Motor_SpeedLoop here: they overwrite PWM.
         * Unconnected wheels must remain off even if connected later.
         */
        for (i = 0; i < MOTOR_NUM; i++)
        {
            if (i != LEFT_REAR_TEST_MOTOR_ID)
            {
                EM_SetDuty(i, 0);
            }
        }
        EM_SetDuty(LEFT_REAR_TEST_MOTOR_ID,
                   (int16_t)(LEFT_REAR_TEST_DIRECTION * LEFT_REAR_TEST_DUTY));

        /* Yield to other tasks; debugger halt is NOT an emergency stop.
         * Use the motor power disconnect to stop the bench test reliably.
         */
        osDelay((tick_hz + 99U) / 100U);
    }
#else
    uint32_t tick = osKernelGetTickCount();
    uint8_t div = 0;

    for (;;)
    {
        Chassis_Update(0.001f);

        div++;
        if (div >= 10)
        {
            div = 0;
            Chassis_Control100Hz();
        }

        tick += 1;
        osDelayUntil(tick);
    }
#endif
}
