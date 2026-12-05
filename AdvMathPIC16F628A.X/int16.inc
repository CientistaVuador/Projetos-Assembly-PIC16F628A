#ifndef INT16_INC
#define INT16_INC
#include <xc.inc>
#include "shared32.inc"
#include "int8.inc"
                                                                                ; Subroutines gerais para lidar com inteiros de 16 bits
PSECT udata_bank0                                                               ; Início do código
                                                            
                                                                                ; Registradores para operações (A / B = C ou A * B = C)
    INT16_A EQU SHARED32_A+2                                                    ; Registrador A
    INT16_B EQU SHARED32_B+2                                                    ; Registrador B
    INT16_C EQU SHARED32_C+2                                                    ; Registrador C
    
                                                                                ; Registradores extras para operações
    INT16_W EQU SHARED32_D+0                                                    ; Registrador W (de trabalho, somente usado para operações temporárias)
    
    INT16_COUNTER EQU SHARED32_D+2                                              ; Registrador para contagem
    INT16_FLAGS EQU SHARED32_D+3                                                ; Registrador para flags
    
                                                                                ; Registradores utilizados pela divisão
    INT16_DIVIDEND  EQU INT16_A                                                 ; Registrador do dividendo (Registrador A)
    INT16_DIVISOR   EQU INT16_B                                                 ; Registrador do divisor (Registrador B)
    INT16_QUOTIENT  EQU INT16_A                                                 ; Registrador do quociente (Registrador A)
    INT16_REMAINDER EQU INT16_C                                                 ; Registrador do resto (Registrador C)
    
                                                                                ; Registradores utilizados pela multiplicação
    INT16_MULTIPLICAND  EQU INT16_A                                             ; Registrador do multiplicando (Registrador A)
    INT16_MULTIPLICATOR EQU INT16_B                                             ; Registrador do multiplicador (Registrador B)
    INT16_PRODUCT       EQU INT16_C                                             ; Registrador do produto/resultado (Registrador C)

                                                                                ; Registradores para conversão em string
    INT16_STRING_VALUE  EQU INT16_A                                             ; Registrador do valor a ser convertido (Registrador A/Dividendo)
    INT16_STRING_LENGTH EQU INT16_B                                             ; Registrador para o tamanho da string

                                                                                ; Registradores para parse de string
    INT16_PARSE_LENGTH EQU INT16_A                                              ; Registrador de comprimento da string
    INT16_PARSE_DIGIT  EQU INT16_B                                              ; Registrador de dígito do parse
    INT16_PARSE_RESULT EQU INT16_C                                              ; Registrador de resultado do parse
    
    int16_iszero MACRO regAddress                                               ; Macro para testar se um valor 16 bits é zero
        movf regAddress+1                                                       ; Testa se o byte baixo é zero
        btfsc STATUS, 2                                                         ; Pula a próxima instrução se não
        movf regAddress+0                                                       ; Testa se o byte alto é zero
    ENDM
    
    int16_abs MACRO regAddress                                                  ; Macro para o absoluto de um valor 16 bits
        btfss regAddress+0, 7                                                   ; Testa se o bit de valor negativo está ativado
        goto $+6                                                                ; Se não, pule as próximas instruções
            comf regAddress+1                                                   ; Se sim, inverta os bits do byte baixo
            comf regAddress+0                                                   ; Inverta os bits do byte alto
            incf regAddress+1                                                   ; Incrementa o byte baixo em 1
            btfsc STATUS, 2                                                     ; Testa se um overflow aconteceu
            incf regAddress+0                                                   ; Se sim, incrementa o byte alto em 1
    ENDM
    
    int16_load MACRO regAddress, litValue                                       ; Macro para carregar um literal 16 bits em um endereço de memória
        movlw litValue && 0x00FF                                                ; Move o byte baixo da literal para W
        movwf regAddress+1                                                      ; Move W para o byte baixo do endereço
        movlw (litValue >> 8) && 0x00FF                                         ; Move o byte alto da literal para W
        movwf regAddress+0                                                      ; Move W para o byte alto do endereço
    ENDM 
    
    int16_clear MACRO regAddress                                                ; Macro para zerar um valor 16 bits
        clrf regAddress+1                                                       ; Limpa o byte baixo
        clrf regAddress+0                                                       ; Limpa o byte alto
    ENDM
    
    int16_rlf MACRO regAddress                                                  ; Macro para rotacionar (esquerda) um valor 16 bits
        rlf regAddress+1                                                        ; Rotaciona o byte baixo
        rlf regAddress+0                                                        ; Rotaciona o byte alto
    ENDM
    
    int16_rrf MACRO regAddress                                                  ; Macro para rotacionar (direita) um valor 16 bits
        rrf regAddress+0                                                        ; Rotaciona o byte alto
        rrf regAddress+1                                                        ; Rotaciona o byte baixo
    ENDM
 
    int16_mov MACRO from, to                                                    ; Macro para mover o valor de um endereço para outro
        movf from+0, 0                                                          ; Move o byte alto para W
        movwf to+0                                                              ; Move W para o destino alto
        movf from+1, 0                                                          ; Move o byte baixo para W
        movwf to+1                                                              ; Move W para o destino baixo
    ENDM
    
    int16_madd MACRO regA, regB                                                 ; Macro para adicionar dois valores 16 bits (resultado em B)
        shared32_add8 regA+1, regB+1                                            ; Adiciona os bytes baixos (sem carry)
        shared32_add8wc regA+0, regB+0                                          ; Adiciona os bytes altos (com carry)
    ENDM
    
    int16_add MACRO regA, regB, resultToB                                       ; Macro para adicionar dois valores 16 bits (destino configurável)
        IF resultToB                                                            ; Se o destino é o endereço B
            int16_madd regA, regB                                               ;   então adicione A ao B, destino B
        ELSE                                                                    ; Se não
            int16_mov regB, INT16_W                                             ;   Mova B para o registrador W
            int16_madd regA, INT16_W                                            ;   Adicione A ao W, destino W
        ENDIF                                                                   ; Fim do if
    ENDM                                                                        ;
    
    int16_msub MACRO regA, regB                                                 ; Macro para subtrair dois valores 16 bits (resultado em A)
        shared32_sub8 regA+1, regB+1                                            ; Subtrai os bytes baixos (sem borrow)
        shared32_sub8wc regA+0, regB+0                                          ; Subtrai os bytes altos (com borrow)
    ENDM
    
    int16_sub MACRO regA, regB, resultToA                                       ; Macro para subtrair dois valores 16 bits (destino configurável)
        IF resultToA                                                            ; Se o destino é o endereço A
            int16_msub regA, regB                                               ;   então subtraia B de A, destino A
        ELSE                                                                    ; Se não
            int16_mov regA, INT16_W                                             ;   Mova A para o registrador W
            int16_msub INT16_W, regB                                            ;   Subtraia B de W, destino W
        ENDIF                                                                   ; Fim do if
    ENDM
    
    int16_inc MACRO regA                                                        ; Incrementa um valor de 16 bits em 1
        incf regA+1                                                             ; Incrementa o byte baixo
        btfsc STATUS, 2                                                         ; Pula a próxima instrução se um overflow não foi gerado
        incf regA+0                                                             ; Incrementa o byte alto
    ENDM
    
    int16_2comp MACRO regA                                                      ; Realiza o complemento de dois de um endereço 16 bits
        comf regA+1                                                             ; Inverte os bits do byte baixo
        comf regA+0                                                             ; Inverte os bits do byte alto
        
        int16_inc regA                                                          ; Adiciona 1
    ENDM
    
    int16_equ MACRO regA, regB, resultToA                                       ; Macro para testar se o valor de um endereço 16 bits é igual a outro
        int16_sub regA, regB, resultToA                                         ; Realiza A - B
        IF resultToA                                                            ; Se o destino é A
            int16_iszero regA                                                   ;   Então teste se A é 0
        ELSE                                                                    ; Se não
            int16_iszero INT16_W                                                ;   Teste se W é 0
        ENDIF                                                                   ; Fim do if
    ENDM
    
    int16_ugeq MACRO regA, regB, resultToA                                      ; Realiza >= (unsigned), inverso é <
        int16_sub regA, regB, resultToA                                         ; Realiza A - B
    ENDM                                                                        ; Resultado no carry de STATUS
    
    int16_uleq MACRO regA, regB, resultToB                                      ; Realiza <= (unsigned), inverso é >
        int16_sub regB, regA, resultToB                                         ; Realiza B - A
    ENDM                                                                        ; Resultado no carry de STATUS
    
    int16_sls MACRO regA, regB, resultToA                                       ; Realiza < (signed), inverso é >=
        int16_sub regA, regB, resultToA                                         ; Realiza A - B
    ENDM                                                                        ; Resultado no sign bit do destino
    
    int16_sgt MACRO regA, regB, resultToB                                       ; Realiza > (signed), inverso é <=
        int16_sub regB, regA, resultToB                                         ; Realiza B - A
    ENDM                                                                        ; Resultado no sign bit do destino
    
    int16_negateif MACRO reg, flagReg, flagBit                                  ; Nega (inverte o sinal) se uma flag estiver ativada
        btfss flagReg, flagBit                                                  ; Testa se a flag está ativada no endereço de flag
        goto $+6                                                                ; Se não, pule as próximas instruções
            comf reg+1                                                          ; Se sim, inverta os bits do byte baixo
            comf reg+0                                                          ; Inverta os bits do byte alto
            incf reg+1                                                          ; Incrementa o byte baixo em 1
            btfsc STATUS, 2                                                     ; Testa se um overflow aconteceu
            incf reg+0                                                          ; Se sim, incrementa o byte alto em 1
    ENDM
    
PSECT code
    int16_sdiv:                                                                 ; Subroutine de divisão 16 bits signed
        
                                                                                ; Cálculo de sinal
        movf INT16_DIVIDEND+0, 0                                                ; Move dividendo (byte alto) para W
        xorwf INT16_DIVISOR+0, 0                                                ; XOR do divisor (byte alto) com W
        andlw 0x80                                                              ; W AND 0x80 (limpa todos os bits exceto o de sinal)
        btfsc INT16_DIVIDEND+0, 7                                               ; Testa se o dividendo é negativo
        iorlw 0x40                                                              ; Se sim, ative o bit de sinal do resto da divisão
        movwf INT16_FLAGS                                                       ; Move W para as flags
        
        bsf INT16_FLAGS, INT8_FLAG_SDIV_BIT                                     ; Ativa o Bit 6: Divisão signed ativada
        
        int16_abs INT16_DIVIDEND                                                ; Absoluto do dividendo
        int16_abs INT16_DIVISOR                                                 ; Absoluto do divisor
        
        goto int16_udiv_sdiv_call                                               ; Chama a divisão unsigned
        int16_udiv_sdiv_call_return:                                            ; Label de retorno da divisão unsigned
        
        int16_negateif INT16_QUOTIENT, INT16_FLAGS, INT8_FLAG_DIV_SIGN_BIT      ; Negativa o quociente se o bit de sinal da divisão estiver ativo
        int16_negateif INT16_REMAINDER, INT16_FLAGS, INT8_FLAG_REM_SIGN_BIT     ; Negativa o resto se o bit de sinal do resto estiver ativo
        
        retlw 0                                                                 ; Retorna 0 (Sucesso na divisão)
    
    int16_udiv:                                                                 ; Subroutine de divisão 16 bits unsigned
        clrf INT16_FLAGS                                                        ; Limpa as flags
        int16_udiv_sdiv_call:                                                   ; Label para chamada da divisão signed
        
        int16_iszero INT16_DIVISOR                                              ; Compara se o divisor é 0
        btfsc STATUS, 2                                                         ; Testa o resultado
        retlw 1                                                                 ; Se sim, retorne 1 no W (Erro de divisão por zero)
        
        int16_clear INT16_REMAINDER                                             ; Limpa o resto
        bcf STATUS, 0                                                           ; Limpa o carry
        
        movlw 16                                                                ; Move 16 para W
        movwf INT16_COUNTER                                                     ; Move W para o contador
        int16_udiv_loop:                                                        ; Label do loop de divisão unsigned
            int16_rlf INT16_DIVIDEND                                            ; Move o dividendo para esquerda (carry na direita)
            int16_rlf INT16_REMAINDER                                           ; Move o resto para esquerda (carry do dividendo na direita)
            int16_uleq INT16_DIVISOR, INT16_REMAINDER, 0                        ; Compara se DIVISOR <= RESTO (resultado em W)
            btfss STATUS, 0                                                     ; Testa o resultado
            goto int16_udiv_loop_no_subtraction                                 ; Se não, pule para a label de sem subtração
                int16_mov INT16_W, INT16_REMAINDER                              ; Se sim, mova W para o resto
            int16_udiv_loop_no_subtraction:                                     ; Label de sem subtração
        decfsz INT16_COUNTER                                                    ; Decrementa o contador em 1, quebra o loop se 0
        goto int16_udiv_loop                                                    ; Repete o loop
        
        int16_rlf INT16_DIVIDEND                                                ; Move o dividendo para esquerda
        
        btfsc INT16_FLAGS, INT8_FLAG_SDIV_BIT                                   ; Testa se a divisão signed foi ativada
        goto int16_udiv_sdiv_call_return                                        ; Se sim, retorne pela label da divisão signed
        retlw 0                                                                 ; Se não, retorne a subroutine
    
    int16_mul:                                                                  ; Subroutine de multiplicação 16 bits (signed e unsigned)
        int16_clear INT16_PRODUCT                                               ; Limpa o produto
        
        movlw 16                                                                ; Move 16 para W
        movwf INT16_COUNTER                                                     ; Move W para o registrador do contador
        int16_mul_loop:                                                         ; Loop de adição da multiplicação
            btfss INT16_MULTIPLICATOR+1, 0                                      ; Testa se o bit menos significante do byte baixo do multiplicador é 1
            goto int16_mul_loop_zero                                            ; Se não, pule para a label de bit 0
                int16_add INT16_MULTIPLICAND, INT16_PRODUCT, 1                  ; Se sim, adicione o multiplicando ao produto
            int16_mul_loop_zero:                                                ; Label de bit 0
            bcf STATUS, 0                                                       ; Limpa o carry
            int16_rlf INT16_MULTIPLICAND                                        ; Multiplicando para esquerda (multiplica por 2)
            int16_rrf INT16_MULTIPLICATOR                                       ; Multiplicador para direita (divide por 2)
        decfsz INT16_COUNTER                                                    ; Decrementa o contador, pula o goto se for zero
        goto int16_mul_loop                                                     ; Repete o loop
        
        return                                                                  ; Retorna a subroutine
    
    int16_sstring:                                                              ; Subroutine para conversão de 16 bits signed em decimal
                                                                                ; Valor a ser convertido deve ser carregado em INT16_STRING_VALUE
                                                                                ; Ponteiro para receber a string deve ser carregado em FSR 
                                                                                ; (até 6 bytes devem estar disponíveis)
                                                                                ; Tamanho da string escrita em INT16_STRING_LENGTH
        clrf INT16_STRING_LENGTH                                                ; Limpa o comprimento da string
        
        btfss INT16_STRING_VALUE+0, 7                                           ; Testa se o valor é negativo
        goto int16_sstring_not_negative                                         ; Se não, pule para a label de não negativo
            movlw '-'                                                           ; Se sim, mova '-' para W
            movwf INDF                                                          ; Mova W para o endereço atual
            incf FSR                                                            ; Incrementa o ponteiro da string
            incf INT16_STRING_LENGTH                                            ; Incrementa o comprimento da string
            
            int16_2comp INT16_STRING_VALUE                                      ; Realiza 2's complement para inverter o sinal
        int16_sstring_not_negative:                                             ; Label de string não negativa
        
        goto int16_ustring_signed_skip                                          ; Pula para a label de conversão unsigned
    
    int16_ustring:                                                              ; Subroutine para conversão de 16 bits unsigned em decimal
        clrf INT16_STRING_LENGTH                                                ; Limpa o comprimento da string
        int16_ustring_signed_skip:                                              ; Label para pular a limpeza do comprimento da string (utilizado pelo signed)
        
                                                                                ; INT16_FLAGS é utilizado para guardar se um caractere não zero já foi escrito
        clrf INT16_FLAGS                                                        ; Limpa a flag de não zero
        
                                                                                ; Loop com shift
        movlw 0x20                                                              ; Move 0x20 (100000 em binário) para W
        movwf INT16_COUNTER                                                     ; Move W para o contador
        int16_ustring_loop:                                                     ; Label do loop
            bcf STATUS, 0                                                       ; Limpa o carry
            rrf INT16_COUNTER                                                   ; Contador move-se para direita, carry colocado na esquerda
            
            clrf INT16_W+0                                                      ; Limpa o byte alto do W
            
            btfss INT16_COUNTER, 4                                              ; Valor 10000 para W (contador 10000)
            goto int16_ustring_loop_not_10000 
                int16_load INT16_W, 10000
            int16_ustring_loop_not_10000:
            
            btfss INT16_COUNTER, 3                                              ; Valor 1000 para W (contador 1000)
            goto int16_ustring_loop_not_1000
                int16_load INT16_W, 1000
            int16_ustring_loop_not_1000:
            
            btfss INT16_COUNTER, 2                                              ; Valor 100 para W (contador 100)
            goto int16_ustring_loop_not_100
                movlw 100
                movwf INT16_W+1
            int16_ustring_loop_not_100:
            
            btfss INT16_COUNTER, 1                                              ; Valor 10 para W (contador 10)
            goto int16_ustring_loop_not_10
                movlw 10
                movwf INT16_W+1
            int16_ustring_loop_not_10:
            
            btfsc INT16_COUNTER, 0                                              ; Divisão por 1 não necessita de divisão
            goto int16_ustring_loop_divide_by_one                               ; Pula direto para soltar o caractere
            
            clrf INDF                                                           ; Limpa o valor do endereço atual
            int16_ustring_loop_div:                                             ; Label de divisão
                incf INDF                                                       ; Incrementa o valor do endereço atual em 1
                int16_sub INT16_STRING_VALUE, INT16_W, 1                        ; Realiza valor = valor - w
            btfsc STATUS, 0                                                     ; Testa se o borrow (inverso do carry) (resultado negativo) foi ativado
            goto int16_ustring_loop_div                                         ; Se não, repita o loop da divisão novamente
            int16_add INT16_W, INT16_STRING_VALUE, 1                            ; Realiza valor = w + valor, revertendo a última subtração que causou um resultado negativo
            
                                                                                ; O valor do endereço atual está 1 a frente do que deveria por causa do resultado negativo
            decfsz INDF                                                         ; Realiza endereçoAtual = endereçoAtual - 1, pula a próxima instrução se 0
            goto int16_ustring_loop_next_char                                   ; Se o caractere atual não for 0, esse goto é executado e o caractere é jogado para a string
            
            btfsc INT16_FLAGS, INT8_FLAG_NON_ZERO_CHAR_BIT                      ; Testa a flag para ver se um caractere não zero já foi escrito
            goto int16_ustring_loop_next_char                                   ; Se sim, escreva o caractere atual, mesmo se for 0
            
            goto int16_ustring_loop_continue                                    ; Se não, continue o loop, ignorando o caractere 0 gerado
            
            int16_ustring_loop_divide_by_one:                                   ; Label de divisão por 1
                movf INT16_STRING_VALUE+1, 0                                    ; Move o byte baixo para W
                movwf INDF                                                      ; Move W para o endereço atual
            int16_ustring_loop_next_char:                                       ; Label para escrever o caractere
                movlw '0'                                                       ; W = '0'
                addwf INDF                                                      ; endereçoAtual = W + endereçoAtual
                incf FSR                                                        ; Incrementa o ponteiro da string
                incf INT16_STRING_LENGTH                                        ; Incrementa o comprimento da string
                bsf INT16_FLAGS, INT8_FLAG_NON_ZERO_CHAR_BIT                    ; Ativa a flag de caractere não zero escrito
        int16_ustring_loop_continue:                                            ; Label para continuar o loop
        btfss INT16_COUNTER, 0                                                  ; Testa se o contador está em 1
        goto int16_ustring_loop                                                 ; Se não, repita o loop
        
        return                                                                  ; Retorna a subroutine
        
    int16_pstring:                                                              ; Subroutine para converter string decimal em 16 bits
                                                                                ; Endereço da string deve ser carregada em FSR
                                                                                ; Comprimento da string deve ser definido em INT16_PARSE_LENGTH
                                                                                ; Resultado em INT16_PARSE_RESULT
                                                                                ; Código de erro retornado em W
                                                                                
        movf INT16_PARSE_LENGTH                                                 ; Compara se o comprimento da string é zero
        btfsc STATUS, 2                                                         ; Testa o resultado
        retlw INT8_PARSE_CODE_EMPTY_STRING                                      ; Se sim, retorne o erro de string vazia
        
        clrf INT16_FLAGS                                                        ; Limpa as flags
        int16_clear INT16_PARSE_RESULT                                          ; Limpa o resultado
        
        int16_pstring_loop_start:                                               ; Início do loop
            int8_equ 'F', INDF, 'L', '+'                                        ; Compara se o caractere atual é '+'
            btfsc STATUS, 2                                                     ; Testa o resultado
            goto int16_pstring_loop_start_sign_char                             ; Se sim, pule para o processamento de sinal
            
            int8_equ 'F', INDF, 'L', '-'                                        ; Compara se o caractere atual é '-'
            btfsc STATUS, 2                                                     ; Testa o resultado
            goto int16_pstring_loop_start_sign_char                             ; Se sim, pule para o processamento de sinal
            
            goto int16_pstring_loop                                             ; Se não, processe o loop normalmente
            
            int16_pstring_loop_start_sign_char:                                 ; Label para processamento de sinal
                decfsz INT16_PARSE_LENGTH, 0                                    ; Testa e compara se o comprimento da string é 1
                goto $+2                                                        ; Se não, pule a próxima instrução
                retlw INT8_PARSE_CODE_INVALID_CHARACTER                         ; Se sim, retorne erro de caractere inválido
                
                int8_equ 'F', INDF, 'L', '-'                                    ; Compara se o caractere atual é '-'
                btfsc STATUS, 2                                                 ; Testa o resultado
                bsf INT16_FLAGS, INT8_FLAG_PARSE_SIGN_BIT                       ; Se sim, ativa o sinal
                
                goto int16_pstring_loop_continue                                ; Continua o loop
        int16_pstring_loop:                                                     ; Loop de parse
            movlw '0'                                                           ; Move o caractere '0' para W
            subwf INDF, 0                                                       ; Realiza caractere_atual - W e move para W
            movwf INT16_PARSE_DIGIT                                             ; Move W para o dígito de parse atual
            
            int8_sgeq 'F', INT16_PARSE_DIGIT, 'L', 0                            ; Compara dígito >= 0
            btfss STATUS, 2                                                     ; Testa o resultado
            retlw INT8_PARSE_CODE_INVALID_CHARACTER                             ; Se não, retorne erro de caractere inválido
            
            int8_sleq 'F', INT16_PARSE_DIGIT, 'L', 9                            ; Compara dígito <= 9
            btfss STATUS, 2                                                     ; Testa o resultado
            retlw INT8_PARSE_CODE_INVALID_CHARACTER                             ; Se não, retorne erro de caractere inválido
            
            bcf STATUS, 0                                                       ; Limpa o carry
            
                                                                                ; Multiplica o resultado por 10
                                                                                ; x*8 + x*2 ou (x << 3) + (x << 1)
                                                                                
            int16_rlf INT16_PARSE_RESULT                                        ; Move o resultado para esquerda
            btfsc STATUS, 0                                                     ; Testa se o carry foi ativado (overflow)
            retlw INT8_PARSE_CODE_INTEGER_TOO_LARGE                             ; Se sim, retorne erro de inteiro muito grande
            
            int16_mov INT16_PARSE_RESULT, INT16_W                               ; Move o resultado para W
            
                                                                                ; (x << 2) + W
            int16_rlf INT16_PARSE_RESULT                                        ; Move o resultado para esquerda
            btfsc STATUS, 0                                                     ; Testa se o carry foi ativado (overflow)
            retlw INT8_PARSE_CODE_INTEGER_TOO_LARGE                             ; Se sim, retorne erro de inteiro muito grande
            
            int16_rlf INT16_PARSE_RESULT                                        ; Move o resultado para esquerda
            btfsc STATUS, 0                                                     ; Testa se o carry foi ativado (overflow)
            retlw INT8_PARSE_CODE_INTEGER_TOO_LARGE                             ; Se sim, retorne erro de inteiro muito grande
            
                                                                                ; x + W
            int16_add INT16_W, INT16_PARSE_RESULT, 1                            ; Adiciona W ao resultado
            btfsc STATUS, 0                                                     ; Testa se o carry foi ativado (overflow)
            retlw INT8_PARSE_CODE_INTEGER_TOO_LARGE                             ; Se sim, retorne erro de inteiro muito grande
            
                                                                                ; Adiciona o dígito ao resultado
            movf INT16_PARSE_DIGIT, 0                                           ; Move o dígito para W
            addwf INT16_PARSE_RESULT+1                                          ; Adiciona W ao resultado
            
            btfss STATUS, 0                                                     ; Testa se o carry foi ativado (overflow)
            goto $+4                                                            ; Se não, pule as próximas 3 instruções
            incfsz INT16_PARSE_RESULT+0                                         ; Se sim, incrementa o byte alto do resultado em 1
            goto $+2                                                            ; Se não der overflow, pula a próxima instrução
            retlw INT8_PARSE_CODE_INTEGER_TOO_LARGE                             ; Se der overflow, retorna erro de inteiro muito grande
        int16_pstring_loop_continue:                                            ; Label de continue do loop
        incf FSR                                                                ; Incrementa o endereço atual
        decfsz INT16_PARSE_LENGTH                                               ; Decrementa o comprimento da string, pula a próxima instrução se 0
        goto int16_pstring_loop                                                 ; Repete o loop
        
        int16_negateif INT16_PARSE_RESULT,INT16_FLAGS,INT8_FLAG_PARSE_SIGN_BIT  ; Negativa o resultado se o sinal foi ativado
        
        retlw INT8_PARSE_CODE_OK                                                ; Retorna o código de OK
#endif