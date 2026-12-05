#ifndef CRC_INC
#define CRC_INC
#include <xc.inc>
#include "shared32.inc"
PSECT code                                  ; Início do código
        
    CRC_POLYNOMIAL EQU 0xA7                 ; Polinômio 0xA7
    CRC_COUNTER EQU SHARED32_B+2            ; Contador de loop do CRC
    CRC_VALUE EQU SHARED32_C+2              ; Valor do CRC (Saída e entrada)
                                            ; Para calcular em série faça
                                            ; CRC_VALUE = CRC_VALUE XOR DADO
    
    compute_crc:                            ; Subroutine para calcular um CRC8
        movlw 8                             ; Move 8 para W
        movwf CRC_COUNTER                   ; Move W para o contador
        compute_crc_loop:                   ; Loop do CRC
            bcf STATUS, 0                   ; Limpa o carry (shift insere 0)
            btfsc CRC_VALUE, 7              ; Testa se o bit mais significante
                                            ; do valor do CRC é 1
            goto compute_crc_msb_true       ; Se sim, pule para a label de true
            goto compute_crc_msb_false      ; Se não, pule para a label de false
            
            compute_crc_msb_true:           ; Label de true
                rlf CRC_VALUE               ; Shift de CRC_VALUE para esquerda
                movlw CRC_POLYNOMIAL        ; Move o polinômio para W
                xorwf CRC_VALUE             ; CRC_VALUE = W XOR CRC_VALUE
                goto compute_crc_msb_skip   ; Pule a próxima label
                
            compute_crc_msb_false:          ; Label de false
                rlf CRC_VALUE               ; Shift de CRC_VALUE para esquerda
                
            compute_crc_msb_skip:           ; Label para pular
        decfsz CRC_COUNTER                  ; Decretamenta o contador, pula se 0
        goto compute_crc_loop               ; Refaz o loop novamente (se não 0)
        return                              ; Retorna a subroutine
#endif