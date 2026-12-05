#ifndef SHARED32_INC
#define SHARED32_INC
#include <xc.inc>
PSECT udata_shr         ; 4 Registradores de 32 bits de memória compartilhada
    SHARED32_A: DS 4    ; Registrador A
    SHARED32_B: DS 4    ; Registrador B
    SHARED32_C: DS 4    ; Registrador C
    SHARED32_D: DS 4    ; Registrador D
    
    ; Tabela de alocações para operações de 8 bits
    ; A:
    ;   0: INT8_A, INT8_DIVIDEND, INT8_QUOTIENT, INT8_MULTIPLICAND, INT8_STRING_VALUE
    ;   1: INT8_COUNTER
    ;   2: INT8_STRING_SIGN
    ;   3: <vazio>
    ; B:
    ;   0: INT8_B, INT8_DIVISOR, INT8_MULTIPLICATOR
    ;   1: INT8_SIGN
    ;   2: CRC_COUNTER
    ;   3: <vazio>
    ; C:
    ;   0: INT8_C, INT8_REMAINDER, INT8_PRODUCT
    ;   1: INT8_STRING_COUNTER
    ;   2: CRC_VALUE
    ;   3: <vazio>
    ; D:
    ;   0: INT8_STRING
    ;   1: INT8_STRING
    ;   2: INT8_STRING
    ;   3: INT8_STRING
#endif