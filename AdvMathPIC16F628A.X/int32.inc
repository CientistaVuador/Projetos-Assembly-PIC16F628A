#ifndef INT32_INC
#define INT32_INC
#include <xc.inc>
#include "shared32.inc"
#include "int8.inc"
                                                                                ; Subroutines gerais para lidar com inteiros de 16 bits
PSECT udata_bank0                                                               ; Início do código
                                                                                
                                                                                ; Registradores para operações (A / B = C ou A * B = C)
    INT32_A EQU SHARED32_A                                                      ; Registrador A
    INT32_B EQU SHARED32_B                                                      ; Registrador B
    INT32_C EQU SHARED32_C                                                      ; Registrador C
    
                                                                                ; Registradores extras para operações
    INT32_W EQU SHARED32_D                                                      ; Registrador W (de trabalho, somente usado para operações temporárias)
    
                                                                                ; Os bytes compartilhados só são o suficiente para 4 registradores de 32 bits
                                                                                ; sem espaço para o contador ou flags
                                                                                ; os bytes necessários restantes são alocados no banco 0
    INT32_COUNTER: DS 1                                                         ; Contador
    INT32_FLAGS: DS 1                                                           ; Flags
    INT32_STATUS: DS 1                                                          ; Status (permite que as subroutines possam ser chamadas sem BANKSEL)
    
    int32_push_status MACRO                                                     ; Macro para guardar o STATUS
        swapf STATUS, 0                                                         ; Swap do STATUS para W (swapf não altera o STATUS como o movf)
        BANKSEL INT32_STATUS                                                    ; Seleciona o banco do endereço que guarda o status
        movwf BANKMASK(INT32_STATUS)                                            ; Move W para o endereço que guarda o status
    ENDM
    
    int32_pop_status MACRO                                                      ; Macro para voltar o STATUS ao que foi guardado
        swapf BANKMASK(INT32_STATUS), 0                                         ; Swap do status guardado para W
        movwf STATUS                                                            ; Move W para STATUS
    ENDM

                                                                                ; Registradores utilizados pela divisão
    INT32_DIVIDEND  EQU INT32_A                                                 ; Registrador do dividendo (Registrador A)
    INT32_DIVISOR   EQU INT32_B                                                 ; Registrador do divisor (Registrador B)
    INT32_QUOTIENT  EQU INT32_A                                                 ; Registrador do quociente (Registrador A)
    INT32_REMAINDER EQU INT32_C                                                 ; Registrador do resto (Registrador C)
 
                                                                                ; Registradores utilizados pela multiplicação
    INT32_MULTIPLICAND  EQU INT32_A                                             ; Registrador do multiplicando (Registrador A)
    INT32_MULTIPLICATOR EQU INT32_B                                             ; Registrador do multiplicador (Registrador B)
    INT32_PRODUCT       EQU INT32_C                                             ; Registrador do produto/resultado (Registrador C)
    
                                                                                ; Registradores para conversão em string
    INT32_STRING_VALUE  EQU INT32_A                                             ; Registrador do valor a ser convertido (Registrador A/Dividendo)
    INT32_STRING_LENGTH EQU INT32_B                                             ; Registrador para o tamanho da string
    
                                                                                ; Registradores para parse de string
    INT32_PARSE_LENGTH EQU INT32_A                                              ; Registrador de comprimento da string
    INT32_PARSE_DIGIT  EQU INT32_B                                              ; Registrador de dígito do parse
    INT32_PARSE_RESULT EQU INT32_C                                              ; Registrador de resultado do parse
    
    int32_load MACRO reg, literal                                               ; Macro para carregar um literal 32 bits em um endereço de memória
        movlw (literal >>  0) && 0xFF                                           ; Byte 3 (menos significante)
        movwf reg+3                                                             ;
        movlw (literal >>  8) && 0xFF                                           ; Byte 2
        movwf reg+2                                                             ;
        movlw (literal >> 16) && 0xFF                                           ; Byte 1
        movwf reg+1                                                             ;
        movlw (literal >> 24) && 0xFF                                           ; Byte 0 (mais significante)
        movwf reg+0                                                             ;
    ENDM
    
    int32_madd MACRO regA, regB                                                 ; Macro para adicionar dois valores 32 bits (A + B) (resultado em B)
        shared32_add8 regA+3, regB+3                                            ; Adiciona os bytes 3 (menos significantes) (sem carry)
        shared32_add8wc regA+2, regB+2                                          ; Adiciona os bytes 2 (com carry)
        shared32_add8wc regA+1, regB+1                                          ; Adiciona os bytes 1 (com carry)
        shared32_add8wc regA+0, regB+0                                          ; Adiciona os bytes 0 (mais significantes) (com carry)
    ENDM
    
    int32_msub MACRO regA, regB                                                 ; Macro para subtrair dois valores 32 bits (A - B) (resultado em A)
        shared32_sub8 regA+3, regB+3                                            ; Subtrai os bytes 3 (menos significantes) (sem borrow)
        shared32_sub8wc regA+2, regB+2                                          ; Subtrai os bytes 2 (com borrow)
        shared32_sub8wc regA+1, regB+1                                          ; Subtrai os bytes 1 (com borrow)
        shared32_sub8wc regA+0, regB+0                                          ; Subtrai os bytes 0 (mais significantes) (com borrow)
    ENDM
    
    int32_mov MACRO from, to                                                    ; Macro para mover o valor de um endereço para outro
        movf from+3, 0                                                          ; Byte 3
        movwf to+3                                                              ;
        movf from+2, 0                                                          ; Byte 2
        movwf to+2                                                              ;
        movf from+1, 0                                                          ; Byte 1
        movwf to+1                                                              ;
        movf from+0, 0                                                          ; Byte 0
        movwf to+0                                                              ;
    ENDM
    
    int32_add MACRO regA, regB, toB                                             ; Macro para adicionar dois valores 32 bits (destino configurável)
        IF toB                                                                  ; Se o destino é o endereço B
            int32_madd regA, regB                                               ;   então adicione A ao B, destino B
        ELSE                                                                    ; Se não
            int32_mov regB, INT32_W                                             ;   Mova B para o registrador W
            int32_madd regA, INT32_W                                            ;   Adicione A ao W, destino W
        ENDIF                                                                   ; Fim do if
    ENDM                                                                        ;
    
    int32_sub MACRO regA, regB, toA                                             ; Macro para subtrair dois valores 32 bits (destino configurável)
        IF toA                                                                  ; Se o destino é o endereço A
            int32_msub regA, regB                                               ;   então subtraia B de A, destino A
        ELSE                                                                    ; Se não
            int32_mov regA, INT32_W                                             ;   Mova A para o registrador W
            int32_msub INT32_W, regB                                            ;   Subtraia B de W, destino W
        ENDIF                                                                   ; Fim do if
    ENDM
    
    int32_clear MACRO reg                                                       ; Macro para zerar um valor 32 bits
        clrf reg+3                                                              ; Limpa o byte 3
        clrf reg+2                                                              ; Limpa o byte 2
        clrf reg+1                                                              ; Limpa o byte 1
        clrf reg+0                                                              ; Limpa o byte 0
    ENDM
    
    int32_rlf MACRO reg                                                         ; Macro para rotacionar (esquerda) um valor 32 bits
        rlf reg+3                                                               ; Rotaciona o byte 3
        rlf reg+2                                                               ; Rotaciona o byte 2
        rlf reg+1                                                               ; Rotaciona o byte 1
        rlf reg+0                                                               ; Rotaciona o byte 0
    ENDM
    
    int32_rrf MACRO reg                                                         ; Macro para rotacionar (direita) um valor 32 bits
        rrf reg+0                                                               ; Rotaciona o byte 0
        rrf reg+1                                                               ; Rotaciona o byte 1
        rrf reg+2                                                               ; Rotaciona o byte 2
        rrf reg+3                                                               ; Rotaciona o byte 3
    ENDM
    
    int32_iszero MACRO reg                                                      ; Macro para testar se um valor 32 bits é zero
        movf reg+3                                                              ; Testa o byte 3
        btfsc STATUS, 2                                                         ; Pula se não zero
        movf reg+2                                                              ; Testa o byte 2
        btfsc STATUS, 2                                                         ; Pula se não zero
        movf reg+1                                                              ; Testa o byte 1
        btfsc STATUS, 2                                                         ; Pula se não zero
        movf reg+0                                                              ; Testa o byte 0
    ENDM
    
    int32_comp MACRO reg                                                        ; Macro para inverter um valor 32 bits
        comf reg+0                                                              ; Inverte o byte 0
        comf reg+1                                                              ; Inverte o byte 1
        comf reg+2                                                              ; Inverte o byte 2
        comf reg+3                                                              ; Inverte o byte 3
    ENDM
    
    int32_inc MACRO reg                                                         ; Macro para incrementar um valor de 32 bits
        incf reg+3                                                              ; Incrementa o byte 3
        btfsc STATUS, 2                                                         ; Pula se o carry não foi ativado
        incf reg+2                                                              ; Incrementa o byte 2
        btfsc STATUS, 2                                                         ; Pula se o carry não foi ativado
        incf reg+1                                                              ; Incrementa o byte 1
        btfsc STATUS, 2                                                         ; Pula se o carry não foi ativado
        incf reg+0                                                              ; Incrementa o byte 0
    ENDM
    
    int32_2comp MACRO reg                                                       ; Macro para 2's complement de 32 bits
        int32_comp reg                                                          ; Inverte os bits
        int32_inc reg                                                           ; Adiciona 1
    ENDM
    
    int32_abs MACRO reg                                                         ; Macro para o absoluto de 32 bits
        btfss reg+0, 7                                                          ; Testa se o valor é negativo
        goto $+12                                                               ; Se não, pule as próximas instruções
            comf reg+0                                                          ; Se sim, inverta os bits
            comf reg+1                                                          ;
            comf reg+2                                                          ;
            comf reg+3                                                          ;
            incf reg+3                                                          ; Adicione 1
            btfsc STATUS, 2                                                     ;
            incf reg+2                                                          ;
            btfsc STATUS, 2                                                     ;
            incf reg+1                                                          ;
            btfsc STATUS, 2                                                     ;
            incf reg+0                                                          ;
    ENDM
    
    int32_negateif MACRO reg, flagReg, flagBit                                  ; Nega (inverte o sinal) se uma flag estiver ativada
        btfss flagReg, flagBit                                                  ; Testa se a flag está ativada no endereço de flag
        goto $+12                                                               ; Se não, pule as próximas instruções
            comf reg+0                                                          ; Se sim, inverta os bits
            comf reg+1                                                          ;
            comf reg+2                                                          ;
            comf reg+3                                                          ;
            incf reg+3                                                          ; Adicione 1
            btfsc STATUS, 2                                                     ;
            incf reg+2                                                          ;
            btfsc STATUS, 2                                                     ;
            incf reg+1                                                          ;
            btfsc STATUS, 2                                                     ;
            incf reg+0                                                          ;
    ENDM
    
    int32_equ MACRO regA, regB, toA                                             ; Macro para testar se o valor 32 bits de um endereço é igual a outro
        int32_sub regA, regB, toA                                               ; Realiza A - B
        IF toA                                                                  ; Se o destino é A
            int32_iszero regA                                                   ;   Então teste se A é 0
        ELSE                                                                    ; Se não
            int32_iszero INT32_W                                                ;   Teste se W é 0
        ENDIF                                                                   ; Fim do if
    ENDM
    
    int32_ugeq MACRO regA, regB, toA                                            ; Realiza >= (unsigned), inverso é <
        int32_sub regA, regB, toA                                               ; Realiza A - B
    ENDM                                                                        ; Resultado no carry de STATUS
    
    int32_uleq MACRO regA, regB, toB                                            ; Realiza <= (unsigned), inverso é >
        int32_sub regB, regA, toB                                               ; Realiza B - A
    ENDM                                                                        ; Resultado no carry de STATUS
    
    int32_sls MACRO regA, regB, toA                                             ; Realiza < (signed), inverso é >=
        int32_sub regA, regB, toA                                               ; Realiza A - B
    ENDM                                                                        ; Resultado no sign bit do destino
    
    int32_sgt MACRO regA, regB, toB                                             ; Realiza > (signed), inverso é <=
        int32_sub regB, regA, toB                                               ; Realiza B - A
    ENDM                                                                        ; Resultado no sign bit do destino
PSECT code
    int32_sdiv:                                                                 ; Subroutine de divisão 32 bits signed
        int32_push_status                                                       ; Guarda o status
        
                                                                                ; Cálculo de sinal
        movf INT32_DIVIDEND+0, 0                                                ; Move dividendo (byte alto) para W
        xorwf INT32_DIVISOR+0, 0                                                ; XOR do divisor (byte alto) com W
        andlw 0x80                                                              ; W AND 0x80 (limpa todos os bits exceto o de sinal)
        btfsc INT32_DIVIDEND+0, 7                                               ; Testa se o dividendo é negativo
        iorlw 0x40                                                              ; Se sim, ative o bit de sinal do resto da divisão
        movwf BANKMASK(INT32_FLAGS)                                             ; Move W para as flags
        
        bsf BANKMASK(INT32_FLAGS), INT8_FLAG_SDIV_BIT                           ; Ativa o Bit 6: Divisão signed ativada
        
        int32_abs INT32_DIVIDEND                                                ; Absoluto do dividendo
        int32_abs INT32_DIVISOR                                                 ; Absoluto do divisor
        
        goto int32_udiv_sdiv_call                                               ; Chama a divisão unsigned
        int32_udiv_sdiv_call_return:                                            ; Label de retorno da divisão unsigned
        
                                                                                ; Negativa o quociente se o bit de sinal da divisão estiver ativo
        int32_negateif INT32_QUOTIENT, BANKMASK(INT32_FLAGS), INT8_FLAG_DIV_SIGN_BIT
                                                                                ; Negativa o resto se o bit de sinal do resto estiver ativo
        int32_negateif INT32_REMAINDER, BANKMASK(INT32_FLAGS), INT8_FLAG_REM_SIGN_BIT     
        
        int32_pop_status                                                        ; Retorna o status
        retlw 0                                                                 ; Retorna 0 (Sucesso na divisão)
        
    int32_udiv:                                                                 ; Subroutine de divisão 32 bits unsigned
        int32_push_status                                                       ; Guarda o status
        clrf BANKMASK(INT32_FLAGS)                                              ; Limpa as flags
        int32_udiv_sdiv_call:                                                   ; Label para chamada da divisão signed
        
        int32_iszero INT32_DIVISOR                                              ; Compara se o divisor é 0
        btfss STATUS, 2                                                         ; Testa o resultado
        goto int32_udiv_no_div_by_zero                                          ; Se não, vá para a label de sem divisão por zero
            int32_pop_status                                                    ; Retorna o status
            retlw 1                                                             ; Retorna 1 no W (Erro de divisão por zero)
        int32_udiv_no_div_by_zero:                                              ; Label de sem divisão por zero
        
        int32_clear INT32_REMAINDER                                             ; Limpa o resto
        bcf STATUS, 0                                                           ; Limpa o carry
        
        movlw 32                                                                ; Move 32 para W
        movwf BANKMASK(INT32_COUNTER)                                           ; Move W para o contador
        int32_udiv_loop:                                                        ; Label do loop de divisão unsigned
            int32_rlf INT32_DIVIDEND                                            ; Move o dividendo para esquerda (carry na direita)
            int32_rlf INT32_REMAINDER                                           ; Move o resto para esquerda (carry do dividendo na direita)
            int32_uleq INT32_DIVISOR, INT32_REMAINDER, 0                        ; Compara se DIVISOR <= RESTO (resultado em W)
            btfss STATUS, 0                                                     ; Testa o resultado
            goto int32_udiv_loop_no_subtraction                                 ; Se não, pule para a label de sem subtração
                int32_mov INT32_W, INT32_REMAINDER                              ; Se sim, mova W para o resto
            int32_udiv_loop_no_subtraction:                                     ; Label de sem subtração
        decfsz BANKMASK(INT32_COUNTER)                                          ; Decrementa o contador em 1, quebra o loop se 0
        goto int32_udiv_loop                                                    ; Repete o loop
        
        int32_rlf INT32_DIVIDEND                                                ; Move o dividendo para esquerda
        
        btfsc BANKMASK(INT32_FLAGS), INT8_FLAG_SDIV_BIT                         ; Testa se a divisão signed foi ativada
        goto int32_udiv_sdiv_call_return                                        ; Se sim, retorne pela label da divisão signed
        
        int32_pop_status                                                        ; Se não, retorna o status
        retlw 0                                                                 ; Retorna a subroutine
    
    int32_mul:                                                                  ; Subroutine de multiplicação 32 bits (signed e unsigned)
        int32_push_status                                                       ; Guarda o status
        int32_clear INT32_PRODUCT                                               ; Limpa o produto
        
        movlw 32                                                                ; Move 32 para W
        movwf BANKMASK(INT32_COUNTER)                                           ; Move W para o registrador do contador
        int32_mul_loop:                                                         ; Loop de adição da multiplicação
            btfss INT32_MULTIPLICATOR+3, 0                                      ; Testa se o bit menos significante do byte baixo do multiplicador é 1
            goto int32_mul_loop_zero                                            ; Se não, pule para a label de bit 0
                int32_add INT32_MULTIPLICAND, INT32_PRODUCT, 1                  ; Se sim, adicione o multiplicando ao produto
            int32_mul_loop_zero:                                                ; Label de bit 0
            bcf STATUS, 0                                                       ; Limpa o carry
            int32_rlf INT32_MULTIPLICAND                                        ; Multiplicando para esquerda (multiplica por 2)
            int32_rrf INT32_MULTIPLICATOR                                       ; Multiplicador para direita (divide por 2)
        decfsz BANKMASK(INT32_COUNTER)                                          ; Decrementa o contador, pula o goto se for zero
        goto int32_mul_loop                                                     ; Repete o loop
        
        int32_pop_status                                                        ; Retorna o status
        return                                                                  ; Retorna a subroutine
    
    int32_sstring:                                                              ; Subroutine para conversão de 32 bits signed em decimal
                                                                                ; Valor a ser convertido deve ser carregado em INT32_STRING_VALUE
                                                                                ; Ponteiro para receber a string deve ser carregado em FSR 
                                                                                ; (até 11 bytes devem estar disponíveis)
                                                                                ; Tamanho da string escrita em INT32_STRING_LENGTH
        
        int32_push_status                                                       ; Guarda o status
        clrf INT32_STRING_LENGTH                                                ; Limpa o comprimento da string
        
        btfss INT32_STRING_VALUE+0, 7                                           ; Testa se o valor é negativo
        goto int32_sstring_not_negative                                         ; Se não, pule para a label de não negativo
            movlw '-'                                                           ; Se sim, mova '-' para W
            movwf INDF                                                          ; Mova W para o endereço atual
            incf FSR                                                            ; Incrementa o ponteiro da string
            incf INT32_STRING_LENGTH                                            ; Incrementa o comprimento da string
            
            int32_2comp INT32_STRING_VALUE                                      ; Realiza 2's complement para inverter o sinal
        int32_sstring_not_negative:                                             ; Label de string não negativa
        
        goto int32_ustring_signed_skip                                          ; Pula para a label de conversão unsigned
    
    int32_ustring:                                                              ; Subroutine para conversão de 32 bits unsigned em decimal
        int32_push_status                                                       ; Guarda o status
        clrf INT32_STRING_LENGTH                                                ; Limpa o comprimento da string
        int32_ustring_signed_skip:                                              ; Label para pular a limpeza do comprimento da string (utilizado pelo signed)
        
                                                                                ; INT32_FLAGS é utilizado para guardar se um caractere não zero já foi escrito
        clrf BANKMASK(INT32_FLAGS)                                              ; Limpa as flags
        
                                                                                ; Loop com shift
        bsf BANKMASK(INT32_FLAGS), 7                                            ; Começa contando no modo 4 bytes
        movlw 0x04                                                              ; Move 0x04 (100 em binário) para W
        movwf BANKMASK(INT32_COUNTER)                                           ; Move W para o contador
        int32_ustring_loop:                                                     ; Label do loop
            bcf STATUS, 0                                                       ; Limpa o carry
            rrf BANKMASK(INT32_COUNTER)                                         ; Contador move-se para direita, carry colocado na esquerda
            
            int32_clear INT32_W                                                 ; Limpa os bytes do W
            
            btfsc BANKMASK(INT32_FLAGS), 7                                      ; Testa se está no modo de 4 bytes
            goto int32_ustring_loop_4_byte_mode                                 ; Se sim, pule para o modo de 4 bytes
            btfsc BANKMASK(INT32_FLAGS), 6                                      ; Testa se está no modo de 3 bytes
            goto int32_ustring_loop_3_byte_mode                                 ; Se sim, pule para o modo de 3 bytes
            btfsc BANKMASK(INT32_FLAGS), 5                                      ; Testa se está no modo de 2 bytes
            goto int32_ustring_loop_2_byte_mode                                 ; Se sim, pule para o modo de 2 bytes
            
                                                                                ; Tabela de seleção de valores para o divisor
            int32_ustring_loop_1_byte_mode:
                btfsc BANKMASK(INT32_COUNTER), 2
                goto int32_ustring_loop_1_byte_mode_100
                btfsc BANKMASK(INT32_COUNTER), 1
                goto int32_ustring_loop_1_byte_mode_10
                goto int32_ustring_loop_divide_by_one
                int32_ustring_loop_1_byte_mode_10:
                    movlw 0x0A
                    movwf INT32_W+3
                    goto int32_ustring_loop_mode_selection_done
                int32_ustring_loop_1_byte_mode_100:
                    movlw 0x64
                    movwf INT32_W+3
                    goto int32_ustring_loop_mode_selection_done
            int32_ustring_loop_2_byte_mode:
                btfsc BANKMASK(INT32_COUNTER), 1
                goto int32_ustring_loop_2_byte_mode_10000
                int32_ustring_loop_2_byte_mode_1000:
                    movlw 0x03
                    movwf INT32_W+2
                    movlw 0xE8
                    movwf INT32_W+3
                    goto int32_ustring_loop_mode_selection_done
                int32_ustring_loop_2_byte_mode_10000:
                    movlw 0x27
                    movwf INT32_W+2
                    movlw 0x10
                    movwf INT32_W+3
                    goto int32_ustring_loop_mode_selection_done
            int32_ustring_loop_3_byte_mode:
                btfsc BANKMASK(INT32_COUNTER), 2
                goto int32_ustring_loop_3_byte_mode_10000000
                btfsc BANKMASK(INT32_COUNTER), 1
                goto int32_ustring_loop_3_byte_mode_1000000
                int32_ustring_loop_3_byte_mode_100000:
                    movlw 0x01
                    movwf INT32_W+1
                    movlw 0x86
                    movwf INT32_W+2
                    movlw 0xA0
                    movwf INT32_W+3
                    goto int32_ustring_loop_mode_selection_done
                int32_ustring_loop_3_byte_mode_1000000:
                    movlw 0x0F
                    movwf INT32_W+1
                    movlw 0x42
                    movwf INT32_W+2
                    movlw 0x40
                    movwf INT32_W+3
                    goto int32_ustring_loop_mode_selection_done
                int32_ustring_loop_3_byte_mode_10000000:
                    movlw 0x98
                    movwf INT32_W+1
                    movlw 0x96
                    movwf INT32_W+2
                    movlw 0x80
                    movwf INT32_W+3
                    goto int32_ustring_loop_mode_selection_done
            int32_ustring_loop_4_byte_mode:
                btfsc BANKMASK(INT32_COUNTER), 1
                goto int32_ustring_loop_4_byte_mode_1000000000
                int32_ustring_loop_4_byte_mode_100000000:
                    movlw 0x05
                    movwf INT32_W+0
                    movlw 0xF5
                    movwf INT32_W+1
                    movlw 0xE1
                    movwf INT32_W+2
                    goto int32_ustring_loop_mode_selection_done
                int32_ustring_loop_4_byte_mode_1000000000:
                    movlw 0x3B
                    movwf INT32_W+0
                    movlw 0x9A
                    movwf INT32_W+1
                    movlw 0xCA
                    movwf INT32_W+2
                    goto int32_ustring_loop_mode_selection_done
            int32_ustring_loop_mode_selection_done:
            
            clrf INDF                                                           ; Limpa o valor do endereço atual
            int32_ustring_loop_div:                                             ; Label de divisão
                incf INDF                                                       ; Incrementa o valor do endereço atual em 1
                int32_sub INT32_STRING_VALUE, INT32_W, 1                        ; Realiza valor = valor - w
            btfsc STATUS, 0                                                     ; Testa se o borrow (inverso do carry) (resultado negativo) foi ativado
            goto int32_ustring_loop_div                                         ; Se não, repita o loop da divisão novamente
            int32_add INT32_W, INT32_STRING_VALUE, 1                            ; Realiza valor = w + valor, revertendo a última subtração que causou um resultado negativo
            
                                                                                ; O valor do endereço atual está 1 a frente do que deveria por causa do resultado negativo
            decfsz INDF                                                         ; Realiza endereçoAtual = endereçoAtual - 1, pula a próxima instrução se 0
            goto int32_ustring_loop_next_char                                   ; Se o caractere atual não for 0, esse goto é executado e o caractere é jogado para a string
            
            btfsc BANKMASK(INT32_FLAGS), INT8_FLAG_NON_ZERO_CHAR_BIT            ; Testa a flag para ver se um caractere não zero já foi escrito
            goto int32_ustring_loop_next_char                                   ; Se sim, escreva o caractere atual, mesmo se for 0
            
            goto int32_ustring_loop_continue                                    ; Se não, continue o loop, ignorando o caractere 0 gerado
            
            int32_ustring_loop_divide_by_one:                                   ; Label de divisão por 1
                movf INT32_STRING_VALUE+3, 0                                    ; Move o byte baixo para W
                movwf INDF                                                      ; Move W para o endereço atual
            int32_ustring_loop_next_char:                                       ; Label para escrever o caractere
                movlw '0'                                                       ; W = '0'
                addwf INDF                                                      ; endereçoAtual = W + endereçoAtual
                incf FSR                                                        ; Incrementa o ponteiro da string
                incf INT32_STRING_LENGTH                                        ; Incrementa o comprimento da string
                bsf BANKMASK(INT32_FLAGS), INT8_FLAG_NON_ZERO_CHAR_BIT          ; Ativa a flag de caractere não zero escrito
        int32_ustring_loop_continue:                                            ; Label para continuar o loop
        btfss BANKMASK(INT32_COUNTER), 0                                        ; Testa se o contador está em 1
        goto int32_ustring_loop                                                 ; Se não, repita o loop
        
        bcf STATUS, 0                                                           ; Limpa o carry
        rrf BANKMASK(INT32_FLAGS)                                               ; Flags para direita
        btfsc STATUS, 0                                                         ; Testa se o carry foi ativado (bit caractere não zero)
        bsf BANKMASK(INT32_FLAGS), INT8_FLAG_NON_ZERO_CHAR_BIT                  ; Se sim, redefina o bit caractere não zero para 1
        
        btfss BANKMASK(INT32_FLAGS), 6                                          ; Testa se o modo é 3 bytes
        goto int32_ustring_not_3_byte_mode                                      ; Se não, pule o código de 3 bytes
            movlw 0x08                                                          ; Move 0x08 (1000 em binário) para W
            movwf BANKMASK(INT32_COUNTER)                                       ; Move W para o contador
            goto int32_ustring_loop                                             ; Repete o loop
        int32_ustring_not_3_byte_mode:                                          ; Label para pular o código de 3 bytes
    
        btfss BANKMASK(INT32_FLAGS), 5                                          ; Testa se o modo é 2 bytes
        goto int32_ustring_not_2_byte_mode                                      ; Se não, pule o código de 2 bytes
            movlw 0x04                                                          ; Move 0x04 (100 em binário) para W
            movwf BANKMASK(INT32_COUNTER)                                       ; Move W para o contador
            goto int32_ustring_loop                                             ; Repete o loop
        int32_ustring_not_2_byte_mode:                                          ; Label para pular o código de 3 bytes
        
        btfss BANKMASK(INT32_FLAGS), 4                                          ; Testa se o modo é 1 byte
        goto int32_ustring_not_1_byte_mode                                      ; Se não, pule o código de 1 byte
            movlw 0x08                                                          ; Move 0x08 (1000 em binário) para W
            movwf BANKMASK(INT32_COUNTER)                                       ; Move W para o contador
            goto int32_ustring_loop                                             ; Repete o loop
        int32_ustring_not_1_byte_mode:                                          ; Label para pular o código de 3 bytes
                                                                                ; Se nenhuma das condições forem atendidas, o loop está terminado
                                                                                
        int32_pop_status                                                        ; Retorna o status guardado
        return                                                                  ; Retorna a subroutine
    
    int32_pstring:                                                              ; Subroutine para converter string decimal em 32 bits
                                                                                ; Endereço da string deve ser carregada em FSR
                                                                                ; Comprimento da string deve ser definido em INT32_PARSE_LENGTH
                                                                                ; Resultado em INT32_PARSE_RESULT
                                                                                ; Código de erro retornado em W
                                                                                
        movf INT32_PARSE_LENGTH                                                 ; Compara se o comprimento da string é zero
        btfsc STATUS, 2                                                         ; Testa o resultado
        retlw INT8_PARSE_CODE_EMPTY_STRING                                      ; Se sim, retorne o erro de string vazia
        
        int32_push_status                                                       ; Guarda o status
        clrf BANKMASK(INT32_FLAGS)                                              ; Limpa as flags
        int32_clear INT32_PARSE_RESULT                                          ; Limpa o resultado
        
        int32_pstring_loop_start:                                               ; Início do loop
            int8_equ 'F', INDF, 'L', '+'                                        ; Compara se o caractere atual é '+'
            btfsc STATUS, 2                                                     ; Testa o resultado
            goto int32_pstring_loop_start_sign_char                             ; Se sim, pule para o processamento de sinal
            
            int8_equ 'F', INDF, 'L', '-'                                        ; Compara se o caractere atual é '-'
            btfsc STATUS, 2                                                     ; Testa o resultado
            goto int32_pstring_loop_start_sign_char                             ; Se sim, pule para o processamento de sinal
            
            goto int32_pstring_loop                                             ; Se não, processe o loop normalmente
            
            int32_pstring_loop_start_sign_char:                                 ; Label para processamento de sinal
                decfsz INT32_PARSE_LENGTH, 0                                    ; Testa e compara se o comprimento da string é 1
                goto $+2                                                        ; Se não, pule a próxima instrução
                goto int32_pstring_loop_char_error                              ; Se sim, retorne erro de caractere inválido
                
                int8_equ 'F', INDF, 'L', '-'                                    ; Compara se o caractere atual é '-'
                btfsc STATUS, 2                                                 ; Testa o resultado
                bsf BANKMASK(INT32_FLAGS), INT8_FLAG_PARSE_SIGN_BIT             ; Se sim, ativa o sinal
                
                goto int32_pstring_loop_continue                                ; Continua o loop
        int32_pstring_loop:                                                     ; Loop de parse
            movlw '0'                                                           ; Move o caractere '0' para W
            subwf INDF, 0                                                       ; Realiza caractere_atual - W e move para W
            movwf INT32_PARSE_DIGIT                                             ; Move W para o dígito de parse atual
            
            int8_sgeq 'F', INT32_PARSE_DIGIT, 'L', 0                            ; Compara dígito >= 0
            btfss STATUS, 2                                                     ; Testa o resultado
            goto int32_pstring_loop_char_error                                  ; Se não, vá para a label de erro
            
            int8_sleq 'F', INT32_PARSE_DIGIT, 'L', 9                            ; Compara dígito <= 9
            btfss STATUS, 2                                                     ; Testa o resultado
            goto int32_pstring_loop_char_error                                  ; Se não, vá para a label de erro
            
            bcf STATUS, 0                                                       ; Limpa o carry
            
                                                                                ; Multiplica o resultado por 10
                                                                                ; x*8 + x*2 ou (x << 3) + (x << 1)
                                                                                
            int32_rlf INT32_PARSE_RESULT                                        ; Move o resultado para esquerda
            btfsc STATUS, 0                                                     ; Testa se o carry foi ativado (overflow)
            goto int32_pstring_loop_int_error                                   ; Se sim, vá para a label de erro
            
            int32_mov INT32_PARSE_RESULT, INT32_W                               ; Move o resultado para W
            
                                                                                ; (x << 2) + W
            int32_rlf INT32_PARSE_RESULT                                        ; Move o resultado para esquerda
            btfsc STATUS, 0                                                     ; Testa se o carry foi ativado (overflow)
            goto int32_pstring_loop_int_error                                   ; Se sim, vá para a label de erro
            
            int32_rlf INT32_PARSE_RESULT                                        ; Move o resultado para esquerda
            btfsc STATUS, 0                                                     ; Testa se o carry foi ativado (overflow)
            goto int32_pstring_loop_int_error                                   ; Se sim, vá para a label de erro
            
                                                                                ; x + W
            int32_add INT32_W, INT32_PARSE_RESULT, 1                            ; Adiciona W ao resultado
            btfsc STATUS, 0                                                     ; Testa se o carry foi ativado (overflow)
            goto int32_pstring_loop_int_error                                   ; Se sim, vá para a label de erro
            
                                                                                ; Adiciona o dígito ao resultado
            movf INT32_PARSE_DIGIT, 0                                           ; Move o dígito para W
            addwf INT32_PARSE_RESULT+3                                          ; Adiciona W ao resultado
            
            btfss STATUS, 0                                                     ; Testa se o carry foi ativado
            goto int32_pstring_loop_no_carry                                    ; Se não, pule para a label sem carry
                incfsz INT32_PARSE_RESULT+2                                     ; Se sim, incremente o byte 2 do resultado em 1, pule se um overflow
                goto int32_pstring_loop_no_carry                                ; Se não, pule para a label sem carry
                    incfsz INT32_PARSE_RESULT+1                                 ; Se sim, incremente o byte 1 do resultado em 1, pule se um overflow
                    goto int32_pstring_loop_no_carry                            ; Se não, pule para a label sem carry
                        incfsz INT32_PARSE_RESULT+0                             ; Se sim, incremente o byte 0 do resultado em 1, pule se um overflow
                        goto int32_pstring_loop_no_carry                        ; Se não, pule para a label sem carry
                        goto int32_pstring_loop_int_error                       ; Se sim, vá para a label de erro
            int32_pstring_loop_no_carry:                                        ; Label sem carry
            
            goto int32_pstring_loop_continue                                    ; Continua o loop sem erros
            
            int32_pstring_loop_char_error:                                      ; Label de erro de caractere inválido
                int32_pop_status                                                ; Retorna o status guardado
                retlw INT8_PARSE_CODE_INVALID_CHARACTER                         ; Retorna erro de caractere inválido
                
            int32_pstring_loop_int_error:                                       ; Label de erro de inteiro muito grande
                int32_pop_status                                                ; Retorna o status guardado
                retlw INT8_PARSE_CODE_INTEGER_TOO_LARGE                         ; Retorna erro de inteiro muito grande
            
        int32_pstring_loop_continue:                                            ; Label de continue do loop
        incf FSR                                                                ; Incrementa o endereço atual
        decfsz INT32_PARSE_LENGTH                                               ; Decrementa o comprimento da string, pula a próxima instrução se 0
        goto int32_pstring_loop                                                 ; Repete o loop
        
                                                                                ; Negativa o resultado se o sinal foi ativado
        int32_negateif INT32_PARSE_RESULT, BANKMASK(INT32_FLAGS), INT8_FLAG_PARSE_SIGN_BIT  
        
        int32_pop_status                                                        ; Retorna o status guardado
        retlw INT8_PARSE_CODE_OK                                                ; Retorna o código de OK
#endif