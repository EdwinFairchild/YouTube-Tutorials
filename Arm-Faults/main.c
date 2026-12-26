#include <stdint.h>

#define SENSOR_TIMEOUT 0xFFFFU

volatile uint32_t trigger;
volatile uint32_t result;

volatile uint16_t samples[] = {SENSOR_TIMEOUT, SENSOR_TIMEOUT, SENSOR_TIMEOUT};
volatile uint32_t capture_address = 0x20100000;
volatile uint32_t record_count = 0x01000000;
volatile float battery_voltage;

//led addressesss
#define RCC_AHB2ENR (*(volatile unsigned int *)0x4002104C)
#define GPIOA_MODER (*(volatile unsigned int *)0x48000000)
#define GPIOA_ODR   (*(volatile unsigned int *)0x48000014)

void enable_led(void){
    // Enable GPIOA clock
    RCC_AHB2ENR |= (1U << 0);
    (void)RCC_AHB2ENR; // Clock enable delay

    // Configure PA5 as output (bits 11:10 = 01)
    GPIOA_MODER &= ~(3U << 10);
    GPIOA_MODER |=  (1U << 10);

}
static uint16_t sensor_read(unsigned channel)
{
    return samples[channel];
}

static uint32_t sensor_read_average(void)
{
    uint32_t total = 0;
    uint32_t valid = 0;

    for (unsigned channel = 0; channel < 3; ++channel) {
        uint16_t reading = sensor_read(channel);
        if (reading == SENSOR_TIMEOUT)
            continue;

        total += reading;
        ++valid;
    }

    return total / valid;  // Case 2: all three sensors timed out, so valid is zero.
}

static uint32_t decode_timestamp(const uint8_t *packet)
{
    // The timestamp follows a one-byte message type.
    const uint32_t *timestamp = (const uint32_t *)&packet[1];
    return *timestamp;  // Case 3: the word load at packet + 1 trips the alignment trap.
}

static uint32_t read_latest_sample(const uint32_t *buffer)
{
    return buffer[0];  // Cases 4 and 9: the sample buffer points outside SRAM, causing a precise BusFault.
}

static void log_temperature(uint32_t *write_cursor, uint32_t temperature)
{
    *write_cursor = temperature;  // Case 5: the bad log cursor causes a buffered write error that can surface later.
}

static void check_firmware_version(unsigned version)
{
    if (version > 3)
        __builtin_trap();  // Case 1: undefined instruction. Case 8: UsageFault is disabled, so it escalates to HardFault.
}

static void send_notification(void)
{
    result = 1;
}

static void restore_callback(uintptr_t saved_address)
{
    // The settings loader rounds every address down to a word boundary.
    void (*callback)(void) = (void (*)(void))(saved_address & ~3u);
    callback();  // Case 6: the saved address lost its Thumb bit, causing an invalid-state UsageFault.
}

static void run_update(uintptr_t entry_point)
{
    void (*start)(void) = (void (*)(void))entry_point;
    start();  // Case 7: the update entry is in an execute-never region, causing a MemManage fault.
}

static void sample_task(void)
{
    const uint32_t *buffer = (const uint32_t *)capture_address;
    result = read_latest_sample(buffer);
}

static void measure_battery(uint16_t adc, const float *offset)
{
    battery_voltage = adc * 3.3f / 4095.0f;
    battery_voltage += *offset;  // Case 10: reading the invalid calibration address faults after the FPU has been used.
}

static void unpack_history(uint32_t count)
{
    volatile uint8_t readings[count];  // Case 12: the unchecked count moves SP outside SRAM.
    readings[0] = 42;  // Case 12: this store uses the invalid stack. Exception entry also fails to save the frame.
    result = readings[0];
}

static void run_demo(uint32_t request)
{
    static const _Alignas(4) uint8_t packet[] = {1, 2, 3, 4, 5};
    const uint32_t *buffer = (const uint32_t *)capture_address;

    switch (request) {
    case 1:  check_firmware_version(255); break;
    case 2:  result = sensor_read_average(); break;
    case 3:  result = decode_timestamp(packet); break;
    case 4:  result = read_latest_sample(buffer); break;
    case 5:  log_temperature((uint32_t *)capture_address, 23); break;
    case 6:  restore_callback((uintptr_t)send_notification); break;
    case 7:  run_update(0xe0000001); break;
    case 8:  check_firmware_version(255); break;
    case 9:  sample_task(); break;
    case 10: measure_battery(2048, (const float *)capture_address); break;
    case 12: unpack_history(record_count); break;
    default: result = 0xdeaddead; break;
    }
}

void configure_faults(uint32_t request);

uint32_t fault_ready(void)
{
    return trigger;
}

void toggle_led(){
    GPIOA_ODR ^= (1U << 5); // Toggle LED
    for( volatile uint32_t count = 0 ; count < 250000;count++);
}

int main(void)
{
    enable_led();
    for (;;) {
        uint32_t request = fault_ready();
        if (request == 0){
            toggle_led();
            continue; //restart loop
        }

        trigger = 0;
        configure_faults(request);
        run_demo(request);

    }
}
