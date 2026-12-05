#ifndef INT8_INC
#define INT8_INC
#include <xc.inc>
#include "shared32.inc"
                                                                                ; Subroutines gerais para lidar com inteiros de 8 bits
PSECT code                                                                      ; Início do código
                                                            
                                                                                ; Registradores para operações (A / B = C ou A * B = C)
    INT8_A EQU SHARED32_A+0                                                     ; Registrador A
    INT8_B EQU SHARED32_B+0                                                     ; Registrador B
    INT8_C EQU SHARED32_C+0                                                     ; Registrador C
                                                                                ; Registradores extras para operações
    INT8_COUNTER EQU SHARED32_A+1                                               ; Registrador para contagem
    INT8_SIGN    EQU SHARED32_B+1                                               ; Registrador para cálculo de sinal
                                                            
                                                                                ; Registradores para conversão em string
    INT8_STRING_COUNTER EQU SHARED32_C+1                                        ; Registrador para contagem
    INT8_STRING_SIGN    EQU SHARED32_A+2                                        ; Registrador para sinal
    INT8_STRING         EQU SHARED32_D                                          ; Registrador para string de saída (4 bytes)
    INT8_STRING_VALUE   EQU INT8_DIVIDEND                                       ; Registrador do valor a ser convertido (Registrador A/Dividendo)
    
                                                                                ; Registradores utilizados pela divisão
    INT8_DIVIDEND  EQU INT8_A                                                   ; Registrador do dividendo (Registrador A)
    INT8_DIVISOR   EQU INT8_B                                                   ; Registrador do divisor (Registrador B)
    INT8_QUOTIENT  EQU INT8_A                                                   ; Registrador do quociente (Registrador A)
    INT8_REMAINDER EQU INT8_C                                                   ; Registrador do resto (Registrador C)
                                                                                ; Quociente e dividendo são o mesmo registrador
                                                            
                                                                                ; Registradores utilizados pela multiplicação
    INT8_MULTIPLICAND  EQU INT8_A                                               ; Registrador do multiplicando (Registrador A)
    INT8_MULTIPLICATOR EQU INT8_B                                               ; Registrador do multiplicador (Registrador B)
    INT8_PRODUCT       EQU INT8_C                                               ; Registrador do produto/resultado (Registrador C)
       
                                                                                ; **Operações de adição e subtração
                                                                                ; ambas recebem A e B e depositam
                                                                                ; o resultado em W**
                                                                                ;
                                                            
                                                            
                                                                                ; Macro genérica para adição 8 bits
                                                                                ; Suporta todas as possibilidades
                                                                                ; Operação A + B -> A/B/W
                                                                                ; typeA -> L para Literal, F para File register
                                                                                ; valueA -> valor de A
                                                                                ; typeB -> L para Literal, F para File register
                                                                                ; valueB -> valor de B
                                                                                ; resultOutput -> Saída (A ou B ou W)
    int8_add MACRO typeA, valueA, typeB, valueB, resultOutput
        IF typeA NE 'L'
            IF typeA NE 'F'
                ERROR "A: Only L (Literal) or F (File) is allowed"
            ENDIF
        ENDIF
        
        IF typeB NE 'L'
            IF typeB NE 'F'
                ERROR "B: Only L (Literal) or F (File) is allowed"
            ENDIF
        ENDIF
        
        IF resultOutput NE 'A'
            IF resultOutput NE 'B'
                IF resultOutput NE 'W'
                    ERROR "OUT: Only A, B or W is allowed for output"
                ENDIF
            ENDIF
        ENDIF
        
        IF typeA = 'L'
            IF typeB = 'L'
                IF resultOutput = 'A'
                    ERROR "L + L -> A is not valid"
                ENDIF
                IF resultOutput = 'B'
                    ERROR "L + L -> B is not valid"
                ENDIF
                IF resultOutput = 'W'
                    movlw valueA + valueB
                ENDIF
            ENDIF
            IF typeB = 'F' 
                IF resultOutput = 'A'
                    ERROR "L + F -> A is not valid"
                ENDIF
                IF resultOutput = 'B'
                    movlw valueA
                    addwf valueB
                ENDIF
                IF resultOutput = 'W'
                    movlw valueA
                    addwf valueB, 0
                ENDIF
            ENDIF
        ENDIF
        IF typeA = 'F'
            IF typeB = 'L' 
                IF resultOutput = 'A'
                    WARN "F + L -> A is slower than L + F -> B"
                    movf valueA, 0
                    addlw valueB
                    movwf valueA
                ENDIF
                IF resultOutput = 'B'
                    ERROR "F + L -> B is not valid"
                ENDIF
                IF resultOutput = 'W'
                    movf valueA, 0
                    addlw valueB
                ENDIF
            ENDIF
            IF typeB = 'F' 
                IF resultOutput = 'A'
                    WARN "F + F -> A is slower than F + F -> B"
                    movf valueA, 0
                    addwf valueB, 0
                    movwf valueA
                ENDIF
                IF resultOutput = 'B'
                    movf valueA, 0
                    addwf valueB
                ENDIF
                IF resultOutput = 'W'
                    movf valueA, 0
                    addwf valueB, 0
                ENDIF
            ENDIF
        ENDIF
    ENDM
                                                                                ; Macro genérica para subtração 8 bits
                                                                                ; Suporta todas as possibilidades
                                                                                ; Operação A - B -> A/B/W
                                                                                ; typeA -> L para Literal, F para File register
                                                                                ; valueA -> valor de A
                                                                                ; typeB -> L para Literal, F para File register
                                                                                ; valueB -> valor de B
                                                                                ; resultOutput -> Saída (A ou B ou W)
    int8_sub MACRO typeA, valueA, typeB, valueB, resultOutput
        IF typeA NE 'L'
            IF typeA NE 'F'
                ERROR "A: Only L (Literal) or F (File) is allowed"
            ENDIF
        ENDIF
        
        IF typeB NE 'L'
            IF typeB NE 'F'
                ERROR "B: Only L (Literal) or F (File) is allowed"
            ENDIF
        ENDIF
        
        IF resultOutput NE 'A'
            IF resultOutput NE 'B'
                IF resultOutput NE 'W'
                    ERROR "OUT: Only A, B or W is allowed for output"
                ENDIF
            ENDIF
        ENDIF
        
        IF typeA = 'L'
            IF typeB = 'L'
                IF resultOutput = 'A'
                    ERROR "L - L -> A is not valid"
                ENDIF
                IF resultOutput = 'B'
                    ERROR "L - L -> B is not valid"
                ENDIF
                IF resultOutput = 'W'
                    movlw valueA - valueB
                ENDIF
            ENDIF
            IF typeB = 'F' 
                IF resultOutput = 'A'
                    ERROR "L - F -> A is not valid"
                ENDIF
                IF resultOutput = 'B'
                    WARN "L - F -> B is slower than L - F -> W"
                    movf valueB, 0
                    sublw valueA
                    movwf valueB
                ENDIF
                IF resultOutput = 'W'
                    movf valueB, 0
                    sublw valueA
                ENDIF
            ENDIF
        ENDIF
        IF typeA = 'F'
            IF typeB = 'L' 
                IF resultOutput = 'A'
                    movlw valueB
                    subwf valueA
                ENDIF
                IF resultOutput = 'B'
                    ERROR "F - L -> B is not valid"
                ENDIF
                IF resultOutput = 'W'
                    movlw valueB
                    subwf valueA, 0
                ENDIF
            ENDIF
            IF typeB = 'F' 
                IF resultOutput = 'A'
                    movf valueB, 0
                    subwf valueA
                ENDIF
                IF resultOutput = 'B'
                    WARN "F - F -> B is slower than F - F -> A"
                    movf valueB, 0
                    subwf valueA, 0
                    movwf valueB
                ENDIF
                IF resultOutput = 'W'
                    movf valueB, 0
                    subwf valueA, 0
                ENDIF
            ENDIF
        ENDIF
    ENDM
                                                                                ; **Operação de igualdade
                                                                                ; Resultado depositado no Z de STATUS**
                                                                                ;
    int8_equ MACRO typeA, valueA, typeB, valueB                                 ; Operação de igualdade 8 bits (A == B)
        int8_sub typeA, valueA, typeB, valueB, 'W'                              ; Realiza A - B
    ENDM                                                                        ; Resultado no Z de STATUS
                                                                                ; NOT (A == B) = (A != B)
                                    
                                                                                ; **Operações de comparação unsigned
                                                                                ; Resultado depositado no C (Carry) de STATUS**
                                                                                ;
    int8_ugeq MACRO typeA, valueA, typeB, valueB                                ; Operação de comp. 8 bits unsigned (A >= B)
        int8_sub typeA, valueA, typeB, valueB, 'W'                              ; Realiza A - B
    ENDM                                                                        ; Resultado no C de STATUS
                                                                                ; NOT (A >= B) = (A < B)
                                                                                ;
    int8_uleq MACRO typeA, valueA, typeB, valueB                                ; Operação de comp. 8 bits unsigned (A <= B)
        int8_sub typeB, valueB, typeA, valueA, 'W'                              ; Realiza B - A
    ENDM                                                                        ; Resultado no C de STATUS
                                                                                ; NOT (A <= B) = (A > B)
                                                            
                                                                                ; **Operações de comparação signed
                                                                                ; Resultado depositado no Z (Zero) de STATUS**
                                                                                ;
    int8_sgeq MACRO typeA, valueA, typeB, valueB                                ; Operação de comp. 8 bits signed (A >= B)
        int8_sub typeA, valueA, typeB, valueB, 'W'                              ; Realiza A - B
        andlw 0x80                                                              ; W AND 0x80
    ENDM                                                                        ; Resultado no Z de STATUS
                                                                                ; NOT (A >= B) = (A < B)
                                                            
    int8_sleq MACRO typeA, valueA, typeB, valueB                                ; Operação de comp. 8 bits signed (A <= B)
        int8_sub typeB, valueB, typeA, valueA, 'W'                              ; Realiza B - A
        andlw 0x80                                                              ; W AND 0x80
    ENDM                                                                        ; Resultado no Z de STATUS
                                                                                ; NOT (A <= B) = (A > B)
                                    
                                                                                ; **Operações signed extras**
                                                                                ;
                                                                                ; Retorna o sinal em uma operação de
    int8_sign MACRO regA, regB                                                  ; multiplicação ou divisão com A e B
        movf regA, 0                                                            ; Move regA para W
        xorwf regB, 0                                                           ; XOR de regB com W
    ENDM                                                                        ; Resultado no sign bit (7) de W
                                                                                ;
    int8_abs MACRO reg                                                          ; Retorna o absoluto de um número 8 bits signed
        btfss reg, 7                                                            ; Testa se o bit 7 é 1
        goto $+3                                                                ; Se não, pule as duas próximas operações
        comf reg                                                                ; Se sim, inverta os bits de reg
        incf reg                                                                ; e adicione 1
    ENDM                                                                        ;
    
    int8_sdiv:                                                                  ; Subroutine de divisão 8 bits signed
        int8_sign INT8_DIVIDEND, INT8_DIVISOR                                   ; Calcula o sinal resultante da operação
        movwf INT8_SIGN                                                         ; Move o sinal resultante para o registrador de sinal
        
        int8_abs INT8_DIVIDEND                                                  ; Absoluto do dividendo
        int8_abs INT8_DIVISOR                                                   ; Absoluto do divisor
        goto int8_udiv_skip_positive_sign                                       ; Vá para a subroutine de divisão unsigned e pule a definição de sinal positivo
        
    int8_udiv:                                                                  ; Subroutine de divisão 8 bits unsigned
        clrf INT8_SIGN                                                          ; Define o sinal para positivo
        int8_udiv_skip_positive_sign:                                           ; Label para pular a definição de sinal positivo
        
        movf INT8_DIVISOR                                                       ; Testa se o divisor é 0
        btfsc STATUS, 2                                                         ; Se sim
        retlw 1                                                                 ; então retorne 1 no W (Erro de divisão por zero)
        
        clrf INT8_REMAINDER                                                     ; Limpa o registrador do resto
        bcf STATUS, 0                                                           ; Limpa o carry
        
        movlw 8                                                                 ; Move 8 para W
        movwf INT8_COUNTER                                                      ; Move W para o registrador do contador
        int8_udiv_loop:                                                         ; Loop de subtração da divisão
            rlf INT8_DIVIDEND                                                   ; Move o dividendo para esquerda (carry na direita)
            rlf INT8_REMAINDER                                                  ; Move o resto para esquerda (carry do dividendo na direita)
            int8_uleq 'F', INT8_DIVISOR, 'F', INT8_REMAINDER                    ; Realiza divisor <= resto (mesmo que resto - divisor)
            btfsc STATUS, 0                                                     ; Testa o resultado da comparação
            movwf INT8_REMAINDER                                                ; Se sim, mova o resultado da subtração da comparação de W para o resto
        decfsz INT8_COUNTER                                                     ; Decrementa o contador, pula o goto se for zero
        goto int8_udiv_loop                                                     ; Retorna para o loop
        
        rlf INT8_DIVIDEND                                                       ; Dividendo para esquerda (carry na direita)
        
        btfss INT8_SIGN, 7                                                      ; Testa se o resultado deveria ser negativo
        goto $+3                                                                ; Se não, pule para a terceira instrução relativa
        comf INT8_QUOTIENT                                                      ; Inverta os bits do quociente
        incf INT8_QUOTIENT                                                      ; Adicione um
        retlw 0                                                                 ; Retorna 0 no W (Sucesso na divisão)
    
    int8_smul:                                                                  ; Divisão 8 bits signed
        int8_sign INT8_MULTIPLICAND, INT8_MULTIPLICATOR                         ; Calcula o sinal resultante da operação
        movwf INT8_SIGN                                                         ; Move o sinal resultante para o registrador de sinal
        
        int8_abs INT8_MULTIPLICAND                                              ; Absoluto do multiplicando
        int8_abs INT8_MULTIPLICATOR                                             ; Absoluto do multiplicador
        goto int8_umul_skip_positive_sign                                       ; Vá para a subroutine de multiplicação unsigned e pule a definição de sinal positivo
    
    int8_umul:                                                                  ; Subroutine de multiplicação 8 bits unsigned
        clrf INT8_SIGN                                                          ; Define o sinal para positivo
        int8_umul_skip_positive_sign:                                           ; Label para pular a definição de sinal positivo
        
        clrf INT8_PRODUCT                                                       ; Limpa o produto
        
        movlw 8                                                                 ; Move 8 para W
        movwf INT8_COUNTER                                                      ; Move W para o registrador do contador
        int8_umul_loop:                                                         ; Loop de adição da multiplicação
            movf INT8_MULTIPLICAND, 0                                           ; Move o multiplicando para W
            btfsc INT8_MULTIPLICATOR, 0                                         ; Testa o bit menos significante do multiplicador é um
            addwf INT8_PRODUCT                                                  ; Se sim, adicione o W ao produto
            bcf STATUS, 0                                                       ; Limpa o carry
            rlf INT8_MULTIPLICAND                                               ; Multiplicando para esquerda (multiplica por 2)
            rrf INT8_MULTIPLICATOR                                              ; Multiplicador para direita (divide por 2)
        decfsz INT8_COUNTER                                                     ; Decrementa o contador, pula o goto se for zero
        goto int8_umul_loop                                                     ; Retorna para o loop
        
        btfss INT8_SIGN, 7                                                      ; Testa se o resultado deveria ser negativo
        goto $+3                                                                ; Se não, pule para a terceira instrução relativa
        comf INT8_PRODUCT                                                       ; Inverta os bits do produto
        incf INT8_PRODUCT                                                       ; Adicione um
        return                                                                  ; Retorna a subroutine
    
    int8_sstring:                                                               ; Subroutine de conversão de 8 bits signed para string decimal
        movf INT8_STRING_VALUE, 0                                               ; Move o valor a ser convertido para W
        movwf INT8_STRING_SIGN                                                  ; Move W para o sinal da string
        int8_abs INT8_STRING_VALUE                                              ; Absoluto do valor a ser convertido
        goto int8_ustring_skip_positive_sign                                    ; Pula para conversão unsigned, pulando sinal positivo
        
    int8_ustring:                                                               ; Subroutine de conversão de 8 bits unsigned para string decimal
        clrf INT8_STRING_SIGN                                                   ; Limpa o sinal (saída sempre positiva)
        int8_ustring_skip_positive_sign:                                        ; Label para pular a limpeza de sinal (usado pela subroutine signed)
        
        movlw ' '                                                               ; Move espaço para W
        movwf INT8_STRING+0                                                     ; Define os caracteres da string para espaço
        movwf INT8_STRING+1                                                     ;
        movwf INT8_STRING+2                                                     ;
        movwf INT8_STRING+3                                                     ;
        
        movlw INT8_STRING+3                                                     ; Ponteiro da string + 3 para W
        movwf FSR                                                               ; W para o registrador de acesso indireto
        
        movlw 10                                                                ; 10 para W
        movwf INT8_DIVISOR                                                      ; W para divisor (divisão por 10)
        movlw 3                                                                 ; 3 para W
        movwf INT8_STRING_COUNTER                                               ; W para o contador (conta até 0)
        int8_ustring_loop:                                                      ; Loop de divisão da string
            call int8_udiv                                                      ; Chama a subroutine de divisão unsigned
            
            movlw '0'                                                           ; Move '0' para W
            addwf INT8_REMAINDER, 0                                             ; Adiciona o resto da divisão no W
            movwf INDF                                                          ; Move W para o caractere atual do acesso indireto
            
            decf FSR                                                            ; Decrementa o ponteiro da string em 1
            
            movf INT8_QUOTIENT                                                  ; Testa se o quociente
            btfsc STATUS, 2                                                     ; (resultado) da divisão é 0
            goto int8_ustring_loop_break                                        ; Se sim, quebre o loop
        decfsz INT8_STRING_COUNTER                                              ; Se não, decremente o contador em 1
        goto int8_ustring_loop                                                  ; Repita o loop se contador não for zero
        int8_ustring_loop_break:                                                ; Label para quebrar o loop
        
        btfss INT8_STRING_SIGN, 7                                               ; Testa se o sinal deve ser negativo
        goto $+3                                                                ; Se não, pule para a terceira instrução relativa
        movlw '-'                                                               ; Se sim, mova o sinal de '-' para W
        movwf INDF                                                              ; Mova W para o caractere atual do acesso indireto
        return                                                                  ; Retorne 
    
    int8_hex:                                                                   ; Subroutine para converter 8 bits em hex
        movf INT8_STRING_VALUE, 0                                               ; Move o valor a ser convertido para W
        movwf INT8_STRING+0                                                     ; W para o caractere 0 da string hex
        movwf INT8_STRING+1                                                     ; W para o caractere 1 da string hex
        
        movlw INT8_STRING+0                                                     ; Endereço do caractere 0 para
        movwf FSR                                                               ; acesso indireto
        
        movlw 2                                                                 ; Move 2 para W
        movwf INT8_STRING_COUNTER                                               ; Move W para o contador
        int8_hex_loop_swap:                                                     ; Label com um swap
            swapf INDF                                                          ; Inverte os conjuntos de 4 bits de lugar AB -> BA
        int8_hex_loop:                                                          ; Loop de conversão para hex
            movf INDF, 0                                                        ; Move o valor do endereço atual para W
            
            andlw 0x0F                                                          ; AND de 0x0F (4 bits mais significantes se tornam 0)
            addlw 0x06                                                          ; Adiciona 6 ao W (Ativa o DC do STATUS se maior ou igual a 10)
            btfsc STATUS, 1                                                     ; Testa se o DC foi ativado
            addlw 0x07                                                          ; Se sim, adicione 7 (Pula os símbolos do ASCII)
            addlw 0x2A                                                          ; Adicione 42 com os 6 anteriores, é equivalente a 48 (caractere '0')
            
            movwf INDF                                                          ; Move o resultado para o endereço atual
            incf FSR                                                            ; Incrementa o endereço
        decfsz INT8_STRING_COUNTER                                              ; Decrementa o contador, pula a próxima instrução se o resultado for 0
        goto int8_hex_loop                                                      ; Realiza o loop novamente
        
        return                                                                  ; Retorna a subroutine
#endif