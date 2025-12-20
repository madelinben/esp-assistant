/**
 * @file TouchCST816.cpp
 * @brief CST816 touch controller driver implementation
 */

#include "TouchCST816.h"

struct CST816_Touch touch_data = {0};
static uint8_t touchInterrupts = 0;

// Internal I2C functions for touch controller
static bool I2C_Read_Touch(uint16_t driverAddr, uint8_t regAddr, uint8_t* regData, uint32_t length) {
    Wire.beginTransmission(driverAddr);
    Wire.write(regAddr);
    if (Wire.endTransmission(true)) {
        printf("Touch I2C read failed\r\n");
        return true;
    }
    Wire.requestFrom(driverAddr, length);
    for (uint32_t i = 0; i < length; i++) {
        *regData++ = Wire.read();
    }
    return true;
}

static bool I2C_Write_Touch(uint8_t driverAddr, uint8_t regAddr, const uint8_t* regData, uint32_t length) {
    Wire.beginTransmission(driverAddr);
    Wire.write(regAddr);
    for (uint32_t i = 0; i < length; i++) {
        Wire.write(*regData++);
    }
    if (Wire.endTransmission(true)) {
        printf("Touch I2C write failed\r\n");
        return false;
    }
    return true;
}

void ARDUINO_ISR_ATTR Touch_CST816_ISR(void) {
    touchInterrupts = true;
}

uint8_t Touch_Init(void) {
    CST816_Touch_Reset();
    uint16_t verification = CST816_Read_cfg();
    CST816_AutoSleep(true);

    pinMode(CST816_INT_PIN, INPUT_PULLUP);
    attachInterrupt(CST816_INT_PIN, Touch_CST816_ISR, FALLING);

    return true;
}

uint8_t CST816_Touch_Reset(void) {
    Set_EXIO(EXIO_PIN1, Low);
    vTaskDelay(pdMS_TO_TICKS(10));
    Set_EXIO(EXIO_PIN1, High);
    vTaskDelay(pdMS_TO_TICKS(50));
    return true;
}

uint16_t CST816_Read_cfg(void) {
    uint8_t buf[3];
    I2C_Read_Touch(CST816_ADDR, CST816_REG_VERSION, buf, 1);
    printf("TouchPad_Version: 0x%02x\r\n", buf[0]);
    I2C_Read_Touch(CST816_ADDR, CST816_REG_CHIP_ID, buf, 3);
    printf("ChipID: 0x%02x  ProjID: 0x%02x  FwVersion: 0x%02x\r\n", buf[0], buf[1], buf[2]);
    return true;
}

void CST816_AutoSleep(bool sleepState) {
    CST816_Touch_Reset();
    uint8_t sleepStateSet = 10;  // Sleep timeout in seconds
    I2C_Write_Touch(CST816_ADDR, CST816_REG_DIS_AUTO_SLEEP, &sleepStateSet, 1);
}

uint8_t Touch_Read_Data(void) {
    uint8_t buf[6];
    I2C_Read_Touch(CST816_ADDR, CST816_REG_GESTURE_ID, buf, 6);

    if (buf[0] != 0x00) {
        touch_data.gesture = (CST816_Gesture)buf[0];
    } else {
        touch_data.gesture = CST816_GESTURE_NONE;
    }

    // ALWAYS update points - this is critical for detecting touch release
    noInterrupts();
    touch_data.points = (uint8_t)buf[1];
    if (touch_data.points > CST816_LCD_TOUCH_MAX_POINTS) {
        touch_data.points = CST816_LCD_TOUCH_MAX_POINTS;
    }
    // Only update x/y when there's an active touch
    if (touch_data.points > 0) {
        touch_data.x = ((buf[2] & 0x0F) << 8) + buf[3];
        touch_data.y = ((buf[4] & 0x0F) << 8) + buf[5];
    }
    interrupts();

    return true;
}

void example_touchpad_read(void) {
    Touch_Read_Data();
    if (touch_data.gesture != CST816_GESTURE_NONE || touch_data.points != 0x00) {
        printf("Touch: X=%u Y=%u points=%d\r\n", touch_data.x, touch_data.y, touch_data.points);
    }
}

void Touch_Loop(void) {
    if (touchInterrupts) {
        touchInterrupts = false;
        example_touchpad_read();
    }
}

String Touch_GestureName(void) {
    switch (touch_data.gesture) {
        case CST816_GESTURE_NONE:         return "NONE";
        case CST816_GESTURE_SWIPE_DOWN:   return "SWIPE DOWN";
        case CST816_GESTURE_SWIPE_UP:     return "SWIPE UP";
        case CST816_GESTURE_SWIPE_LEFT:   return "SWIPE LEFT";
        case CST816_GESTURE_SWIPE_RIGHT:  return "SWIPE RIGHT";
        case CST816_GESTURE_SINGLE_CLICK: return "SINGLE CLICK";
        case CST816_GESTURE_DOUBLE_CLICK: return "DOUBLE CLICK";
        case CST816_GESTURE_LONG_PRESS:   return "LONG PRESS";
        default:                          return "UNKNOWN";
    }
}
