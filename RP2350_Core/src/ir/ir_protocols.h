#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    IR_PROTO_NEC,
    IR_PROTO_SIRC_12,
    IR_PROTO_RC5,
    IR_PROTO_RAW
} ir_protocol_type_t;

// Mã hóa giao thức chuẩn sang chuỗi thời lượng xung (microseconds)
uint16_t ir_encode_nec(uint32_t address, uint32_t command, uint32_t *out_timings);
uint16_t ir_encode_sirc_12(uint32_t address, uint32_t command, uint32_t *out_timings);
uint16_t ir_encode_rc5(uint32_t address, uint32_t command, uint32_t *out_timings);

#ifdef __cplusplus
}
#endif
