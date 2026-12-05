#ifndef SHARED32_INC
#define SHARED32_INC
#include <xc.inc>
PSECT udata_shr         ; 4 Registradores de 32 bits de memória compartilhada
    SHARED32_A: DS 4    ; Registrador A
    SHARED32_B: DS 4    ; Registrador B
    SHARED32_C: DS 4    ; Registrador C
    SHARED32_D: DS 4    ; Registrador D
    
    shared32_add8 MACRO registerA, registerB    ; Adição de 8 bits (sem carry)
        movf registerA, 0                       ; Move registerA para W
        addwf registerB                         ; Adiciona W ao registerB
    ENDM
    
    shared32_add8wc MACRO registerA, registerB  ; Adição de 8 bits (com carry)
        movf registerA, 0                       ; Move registerA para W
        btfsc STATUS, 0                         ; Testa se o carry foi ativado
        incfsz registerA, 0                     ; Se sim, incremente registerA em 1 e mova para W, pule se der overflow
        addwf registerB                         ; Adiciona W ao registerB
    ENDM
    
    shared32_sub8 MACRO registerA, registerB    ; Subtração de 8 bits (sem carry)
        movf registerB, 0                       ; Move registerB para W
        subwf registerA                         ; Realiza A - B
    ENDM
    
    shared32_sub8wc MACRO registerA, registerB  ; Subtração de 8 bits (com carry)
        movf registerB, 0                       ; Move registerB para W
        btfss STATUS, 0                         ; Testa se o borrow foi ativado
        incfsz registerB, 0                     ; Se sim, incremente registerB em 1 e mova para o W, pule se der overflow
        subwf registerA                         ; Realiza A - B
    ENDM
    
    ; Tabela de alocações para operações de 8 bits
    ; A:
    ;   0: <vazio>
    ;   1: INT8_A
    ;           INT8_DIVIDEND
    ;           INT8_QUOTIENT
    ;           INT8_MULTIPLICAND
    ;           INT8_STRING_VALUE
    ;           INT8_PARSE_LENGTH
    ;   2: INT8_COUNTER
    ;   3: INT8_FLAGS
    ; B:
    ;   0: <vazio>
    ;   1: INT8_B
    ;           INT8_DIVISOR
    ;           INT8_MULTIPLICATOR
    ;           INT8_STRING_LENGTH
    ;           INT8_PARSE_DIGIT
    ;   2: CRC_COUNTER
    ;   3: CRC_VALUE
    ; C:
    ;   0: <vazio>
    ;   1: INT8_C
    ;           INT8_REMAINDER
    ;           INT8_PRODUCT
    ;           INT8_PARSE_RESULT
    ;   2: <vazio>
    ;   3: <vazio>
    ; D:
    ;   0: <vazio>
    ;   1: <vazio>
    ;   2: <vazio>
    ;   3: <vazio>
    
    ; Tabela de alocações para operações de 16 bits
    ; A:
    ;   0: <vazio>
    ;   1: <vazio>
    ; 2-3: INT16_A
    ;           INT16_DIVIDEND
    ;           INT16_QUOTIENT
    ;           INT16_MULTIPLICAND
    ;           INT16_STRING_VALUE
    ;           INT16_PARSE_LENGTH
    ; B:
    ;   0: <vazio>
    ;   1: <vazio>
    ; 2-3: INT16_B
    ;           INT16_DIVISOR
    ;           INT16_MULTIPLICATOR
    ;           INT16_STRING_LENGTH
    ;           INT16_PARSE_DIGIT
    ; C:
    ;   0: <vazio>
    ;   1: <vazio>
    ; 2-3: INT16_C
    ;           INT16_REMAINDER
    ;           INT16_PRODUCT
    ;           INT16_PARSE_RESULT
    ; D:
    ; 0-1: INT16_W
    ;   2: INT16_COUNTER
    ;   3: INT16_FLAGS
    
    ; Tabela de alocações para operações de 32 bits
    ; A:
    ; 0-3: INT32_A
    ;           INT32_DIVIDEND
    ;           INT32_QUOTIENT
    ;           INT32_MULTIPLICAND
    ;           INT32_STRING_VALUE
    ;           INT32_PARSE_LENGTH
    ; B:
    ; 0-3: INT32_B
    ;           INT32_DIVISOR
    ;           INT32_MULTIPLICATOR
    ;           INT32_STRING_LENGTH
    ;           INT32_PARSE_DIGIT
    ; C:
    ; 0-3: INT32_C
    ;           INT32_REMAINDER
    ;           INT32_PRODUCT
    ;           INT32_PARSE_RESULT
    ; D:
    ; 0-3: INT32_W
#endif