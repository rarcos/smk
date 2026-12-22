#include "kbdef.h"
#include "user_init.h"
#include "gpio.h"

// Port setup copied from the stock firmware's reset init (0xA38A), so every pin sees what
// it sees under the stock firmware. The RGB anodes (P1/P2/P3) are plain GPIO driven LOW
// until the LED driver takes them over.
//
// The bootloader runs this too, so it must stay plain GPIO setup.

void user_init()
{
    user_gpio_init();
}

void user_gpio_init(void)
{
    DRVCON = DRVCON_UNLOCK_P1;
    P1DRV  = GPIO_DRIVE_25MA;
    DRVCON = DRVCON_UNLOCK_P2;
    P2DRV  = GPIO_DRIVE_25MA;
    DRVCON = DRVCON_UNLOCK_P3;
    P3DRV  = GPIO_DRIVE_25MA;
    DRVCON = DRVCON_UNLOCK_P5;
    P5DRV  = GPIO_DRIVE_25MA;
    DRVCON = DRVCON_LOCK;

    // Latch levels before directions, so no pin glitches on the way to output.
    GPIO_WRITE(0, 0x04); // P0.2 (radio wake) high
    GPIO_WRITE(1, 0x00); // anodes off
    GPIO_WRITE(2, 0x00);
    GPIO_WRITE(3, 0x00);
    // columns and the LED-only P4.6 idle high; P4.1 low, as stock (its use is unknown)
    GPIO_WRITE(4, (uint8_t)(KB_C12_P4_0 | KB_C13_P4_2 | KB_C14_P4_3 | KB_C15_P4_5 | LED_C16_P4_6));
    GPIO_WRITE(5, (uint8_t)(KB_C8_P5_0 | KB_C9_P5_1 | KB_C10_P5_2 | KB_C11_P5_7));
    GPIO_WRITE(6, 0xFF);
    GPIO_WRITE(7, LED_C17_P7_4); // the LED-only P7.4 idles high; P7.6 low

    GPIO_DIR_WRITE(0, RF_UART_WAKE_BIT); // P0.2 out; encoder P0.3/P0.4 and switches P0.5-P0.7 in
    GPIO_DIR_WRITE(1, LED_ANODE_MASK);
    GPIO_DIR_WRITE(2, LED_ANODE_MASK);
    GPIO_DIR_WRITE(3, LED_ANODE_MASK);
    GPIO_DIR_WRITE(4, (uint8_t)(KB_C12_P4_0 | _P4_1 | KB_C13_P4_2 | KB_C14_P4_3 | KB_C15_P4_5 | LED_C16_P4_6));
    GPIO_DIR_WRITE(5, (uint8_t)(KB_C8_P5_0 | KB_C9_P5_1 | KB_C10_P5_2 | KB_C11_P5_7));
    GPIO_DIR_WRITE(6, 0xFF);
    GPIO_DIR_WRITE(7, (uint8_t)(LED_C17_P7_4 | POWER_CTL_P7_6)); // rows P7.0-P7.3, P7.5, CHRG P7.7 in

    GPIO_PULLUP_WRITE(0, 0xF8); // encoder and switches
    GPIO_PULLUP_WRITE(1, LED_ANODE_MASK);
    GPIO_PULLUP_WRITE(2, LED_ANODE_MASK);
    GPIO_PULLUP_WRITE(3, LED_ANODE_MASK);
    GPIO_PULLUP_WRITE(4, 0x6F); // P4.4/P4.7 are driven externally
    GPIO_PULLUP_WRITE(5, 0x9F); // includes rows P5.3/P5.4; P5.5/P5.6 (UART) left alone
    GPIO_PULLUP_WRITE(6, 0xFF);
    GPIO_PULLUP_WRITE(7, 0xFF); // includes rows P7.0-P7.3 and CHRG
}
