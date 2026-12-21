#include <stdint.h>

const uint32_t magic_a = 0x11111111;
__attribute__((section(".my_test_box"))) const uint32_t magic_b = 0x22222222;