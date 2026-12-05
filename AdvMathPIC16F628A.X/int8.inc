#ifndef INT8_INC
#define INT8_INC
#include <xc.inc>
#include "shared32.inc"
                                                                                ; Subroutines gerais para lidar com inteiros de 8 bits
PSECT udata_bank0                                                               ; Início do código
                                                            
                                                                                ; Registradores para operações (A / B = C ou A * B = C)
    INT8_A EQU SHARED32_A+1                                                     ; Registrador A
    INT8_B EQU SHARED32_B+1                                                     ; Registrador B
    INT8_C EQU SHARED32_C+1                                                     ; Registrador C
                                                                                ; Registradores extras para operações
    INT8_COUNTER EQU SHARED32_A+2                                               ; Registrador para contagem
    INT8_FLAGS   EQU SHARED32_A+3                                               ; Registrador para flags
    
                                                                                ; Registradores utilizados pela divisão
    INT8_DIVIDEND  EQU INT8_A                                                   ; Registrador do dividendo (Registrador A)
    INT8_DIVISOR   EQU INT8_B                                                   ; Registrador do divisor (Registrador B)
    INT8_QUOTIENT  EQU INT8_A                                                   ; Registrador do quociente (Registrador A)
    INT8_REMAINDER EQU INT8_C                                                   ; Registrador do resto (Registrador C)
                                                                                ; Quociente e dividendo são o mesmo registrador
    INT8_FLAG_DIV_SIGN_BIT EQU 7                                                ; Flag de sinal da divisão
    INT8_FLAG_REM_SIGN_BIT EQU 6                                                ; Flag de sinal do resto da divisão
    INT8_FLAG_SDIV_BIT     EQU 5                                                ; Flag de divisão signed ativada
                                                                                
                                                            
                                                                                ; Registradores utilizados pela multiplicação
    INT8_MULTIPLICAND  EQU INT8_A                                               ; Registrador do multiplicando (Registrador A)
    INT8_MULTIPLICATOR EQU INT8_B                                               ; Registrador do multiplicador (Registrador B)
    INT8_PRODUCT       EQU INT8_C                                               ; Registrador do produto/resultado (Registrador C)
                                                            
                                                                                ; Registradores para conversão em string
    INT8_STRING_VALUE  EQU INT8_A                                               ; Registrador do valor a ser convertido (Registrador A/Dividendo)
    INT8_STRING_LENGTH EQU INT8_B                                               ; Registrador para o tamanho da string
    INT8_FLAG_NON_ZERO_CHAR_BIT EQU 0                                           ; Flag de caractere não zero escrito
    
                                                                                ; Registradores para parse de string 8 bits
    INT8_PARSE_LENGTH EQU INT8_A                                                ; Registrador de comprimento da string
    INT8_PARSE_DIGIT  EQU INT8_B                                                ; Registrador de dígito do parse
    INT8_PARSE_RESULT EQU INT8_C                                                ; Registrador de resultado do parse
    INT8_FLAG_PARSE_SIGN_BIT EQU 0                                              ; Flag de sinal negativo no parse
    
                                                                                ; Códigos de erro de parse
    INT8_PARSE_CODE_OK                EQU 0                                     ; Código OK
    INT8_PARSE_CODE_EMPTY_STRING      EQU 1                                     ; Erro de string vazia
    INT8_PARSE_CODE_INVALID_CHARACTER EQU 2                                     ; Erro de caractere inválido
    INT8_PARSE_CODE_INTEGER_TOO_LARGE EQU 3                                     ; Erro de inteiro muito grande para 8 bits
    
    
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
    int8_negate MACRO reg                                                       ; Nega um valor 8 bits signed (2's complement)
        comf reg                                                                ; Inverte o bits
        incf reg                                                                ; Adiciona 1
    ENDM                                                                        ;
    
    int8_abs MACRO reg                                                          ; Retorna o absoluto de um número 8 bits signed
        btfss reg, 7                                                            ; Testa se o bit 7 é 1
        goto $+3                                                                ; Se não, pule as duas próximas operações
            comf reg                                                            ; Se sim, inverta os bits de reg
            incf reg                                                            ; e adicione 1
    ENDM                                                                        ;
    
    int8_negateif MACRO reg, flagReg, flagBit                                   ; Negação condicional, nega reg se flagBit em flagReg estiver ativo
        btfss flagReg, flagBit                                                  ; Testa se a flag está ativa
        goto $+3                                                                ; Se não, pule as próximas duas instruções
            comf reg                                                            ; Se sim, inverta os bits de reg
            incf reg                                                            ; e adicione 1
    ENDM                                                                        ;
PSECT code
    
    int8_sdiv:                                                                  ; Subroutine de divisão 8 bits signed
    
                                                                                ; Cálculo de sinal
        movf INT8_DIVIDEND, 0                                                   ; Move INT8_DIVIDEND para W
        xorwf INT8_DIVISOR, 0                                                   ; XOR de INT8_DIVISOR com W
        andlw 0x80                                                              ; W AND 0x80 (limpa todos os bits exceto o de sinal)
        btfsc INT8_DIVIDEND, 7                                                  ; Testa se o dividendo é negativo
        iorlw 0x40                                                              ; Se sim, ative o bit de sinal do resto da divisão
        movwf INT8_FLAGS                                                        ; Move W para INT8_FLAGS
                                                                                ; Bit 7: Sinal do resultado, Bit 6: Sinal do resto
        
        bsf INT8_FLAGS, INT8_FLAG_SDIV_BIT                                      ; Ativa o Bit 6: Divisão signed ativada
        
        int8_abs INT8_DIVIDEND                                                  ; Absoluto do dividendo
        int8_abs INT8_DIVISOR                                                   ; Absoluto do divisor
        
        goto int8_udiv_sdiv_call                                                ; Chama a divisão unsigned
        int8_udiv_sdiv_call_return:                                             ; Label de retorno da divisão unsigned
        
        int8_negateif INT8_QUOTIENT, INT8_FLAGS, INT8_FLAG_DIV_SIGN_BIT         ; Negativa o quociente se o bit de sinal da divisão estiver ativo
        int8_negateif INT8_REMAINDER, INT8_FLAGS, INT8_FLAG_REM_SIGN_BIT        ; Negativa o resto se o bit de sinal do resto estiver ativo
        
        retlw 0                                                                 ; Retorna 0 (Sucesso na divisão)
        
    int8_udiv:                                                                  ; Subroutine de divisão 8 bits unsigned
        clrf INT8_FLAGS                                                         ; Limpa as flags
        int8_udiv_sdiv_call:                                                    ; Label para chamada da divisão signed
        
        movf INT8_DIVISOR                                                       ; Compara se o divisor é 0
        btfsc STATUS, 2                                                         ; Testa o resultado
        retlw 1                                                                 ; Se sim, retorne 1 no W (Erro de divisão por zero)
        
        clrf INT8_REMAINDER                                                     ; Limpa o resto
        bcf STATUS, 0                                                           ; Limpa o carry
        
        movlw 8                                                                 ; Move 8 para W
        movwf INT8_COUNTER                                                      ; Move W para o contador
        int8_udiv_loop:                                                         ; Label do loop de divisão unsigned 
            rlf INT8_DIVIDEND                                                   ; Move o dividendo para esquerda (carry na direita)
            rlf INT8_REMAINDER                                                  ; Move o resto para esquerda (carry do dividendo na direita)
            int8_uleq 'F', INT8_DIVISOR, 'F', INT8_REMAINDER                    ; Compara se DIVISOR <= RESTO
            btfsc STATUS, 0                                                     ; Testa o resultado
            movwf INT8_REMAINDER                                                ; Se sim, mova o resultado para o resto
        decfsz INT8_COUNTER                                                     ; Decrementa o contador em 1, quebra o loop se 0
        goto int8_udiv_loop                                                     ; Repete o loop
        
        rlf INT8_DIVIDEND                                                       ; Move o dividendo para esquerda
        
        btfsc INT8_FLAGS, INT8_FLAG_SDIV_BIT                                    ; Testa se a divisão signed foi ativada
        goto int8_udiv_sdiv_call_return                                         ; Se sim, retorne pela label da divisão signed
        retlw 0                                                                 ; Se não, retorne a subroutine
        
    int8_mul:                                                                   ; Subroutine de multiplicação 8 bits (signed e unsigned)
        clrf INT8_PRODUCT                                                       ; Limpa o produto
        
        movlw 8                                                                 ; Move 8 para W
        movwf INT8_COUNTER                                                      ; Move W para o registrador do contador
        int8_mul_loop:                                                          ; Loop de adição da multiplicação
            movf INT8_MULTIPLICAND, 0                                           ; Move o multiplicando para W
            btfsc INT8_MULTIPLICATOR, 0                                         ; Testa se bit menos significante do multiplicador é um
            addwf INT8_PRODUCT                                                  ; Se sim, adicione o W (multiplicando) ao produto)
            bcf STATUS, 0                                                       ; Limpa o carry
            rlf INT8_MULTIPLICAND                                               ; Multiplicando para esquerda (multiplica por 2)
            rrf INT8_MULTIPLICATOR                                              ; Multiplicador para direita (divide por 2)
        decfsz INT8_COUNTER                                                     ; Decrementa o contador, pula o goto se for zero
        goto int8_mul_loop                                                      ; Repete o loop
        
        return                                                                  ; Retorna a subroutine
    
    int8_sstring:                                                               ; Subroutine para conversão de 8 bits signed em decimal
                                                                                ; Valor a ser convertido deve ser carregado em INT8_STRING_VALUE
                                                                                ; Ponteiro para receber a string deve ser carregado em FSR 
                                                                                ; (até 4 bytes devem estar disponíveis)
                                                                                ; Tamanho da string escrita em INT8_STRING_LENGTH
        clrf INT8_STRING_LENGTH                                                 ; Limpa o comprimento da string
        
        btfss INT8_STRING_VALUE, 7                                              ; Testa se o valor é negativo
        goto int8_sstring_not_negative                                          ; Se não, pule para a label de não negativo
            movlw '-'                                                           ; Se sim, mova '-' para W
            movwf INDF                                                          ; Mova W para o endereço atual
            incf FSR                                                            ; Incrementa o ponteiro da string
            incf INT8_STRING_LENGTH                                             ; Incrementa o comprimento da string
                                                                                
                                                                                ; Usa 2's complement para inverter o sinal
            comf INT8_STRING_VALUE                                              ; Inverte todos os bits
            incf INT8_STRING_VALUE                                              ; Adiciona 1
        int8_sstring_not_negative:                                              ; Label de string não negativa
        
        goto int8_ustring_signed_skip                                           ; Pula para a label de conversão unsigned (pulando a limpeza do comprimento)
    
    int8_ustring:                                                               ; Subroutine para conversão de 8 bits unsigned em decimal
        clrf INT8_STRING_LENGTH                                                 ; Limpa o comprimento da string
        int8_ustring_signed_skip:                                               ; Label para pular a limpeza do comprimento da string (utilizado pelo signed)
                                                                                ; INT8_FLAGS é utilizado para guardar se um caractere não zero já foi escrito
        clrf INT8_FLAGS                                                         ; Limpa a flag de não zero
        
                                                                                ; Loop opera com shift para direita ao invés de decrementar
        movlw 0x08                                                              ; Move 0x08 (1000 em binário) para W
        movwf INT8_COUNTER                                                      ; Move W para o contador
        int8_ustring_loop:                                                      ; Label do loop
            bcf STATUS, 0                                                       ; Limpa o carry
            rrf INT8_COUNTER                                                    ; Contador move-se para direita, carry colocado na esquerda
            
                                                                                ; W opera como o divisor aqui:
                                                                                ; 100 (binário) no contador -> 100 (decimal) para W
                                                                                ; 10 (binário) no contador -> 10 (decimal) para W
                                                                                ; 1 (binário) no contador -> escreve o caractere diretamente
            btfsc INT8_COUNTER, 2                                               ; Testa se o bit 2 (100) está ativado
            movlw 100                                                           ; Se sim, W = 100
            btfsc INT8_COUNTER, 1                                               ; Testa se o bit 1 (10) está ativado
            movlw 10                                                            ; Se sim, W = 10
            btfsc INT8_COUNTER, 0                                               ; Testa se o bit 0 (1) está ativado
            goto int8_ustring_loop_divide_by_one                                ; Se sim, pule para a label de divisão por 1 (escreve o número atual diretamente)
            
            clrf INDF                                                           ; Limpa o valor do endereço atual
            int8_ustring_loop_div:                                              ; Label de divisão
                incf INDF                                                       ; Incrementa o valor do endereço atual em 1
                subwf INT8_STRING_VALUE                                         ; Realiza valor = valor - w
            btfsc STATUS, 0                                                     ; Testa se o borrow (inverso do carry) (resultado negativo) foi ativado
            goto int8_ustring_loop_div                                          ; Se não, repita o loop da divisão novamente
            addwf INT8_STRING_VALUE                                             ; Realiza valor = w + valor, revertendo a última subtração que causou um resultado negativo
            
                                                                                ; O valor do endereço atual está 1 a frente do que deveria por causa do resultado negativo
            decfsz INDF                                                         ; Realiza endereçoAtual = endereçoAtual - 1, pula a próxima instrução se 0
            goto int8_ustring_loop_next_char                                    ; Se o caractere atual não for 0, esse goto é executado e o caractere é jogado para a string
            
            btfsc INT8_FLAGS, INT8_FLAG_NON_ZERO_CHAR_BIT                       ; Testa a flag para ver se um caractere não zero já foi escrito
            goto int8_ustring_loop_next_char                                    ; Se sim, escreva o caractere atual, mesmo se for 0
            
            goto int8_ustring_loop_continue                                     ; Se não, continue o loop, ignorando o caractere 0 gerado
            
            int8_ustring_loop_divide_by_one:                                    ; Label de divisão por 1
                movf INT8_STRING_VALUE, 0                                       ; W = valorAtual
                movwf INDF                                                      ; endereçoAtual = W
            int8_ustring_loop_next_char:                                        ; Label para escrever o caractere
                movlw '0'                                                       ; W = '0'
                addwf INDF                                                      ; endereçoAtual = W + endereçoAtual
                incf FSR                                                        ; Incrementa o ponteiro da string
                incf INT8_STRING_LENGTH                                         ; Incrementa o comprimento da string
                bsf INT8_FLAGS, INT8_FLAG_NON_ZERO_CHAR_BIT                     ; Ativa a flag de caractere não zero escrito
        int8_ustring_loop_continue:                                             ; Label para continuar o loop
        btfss INT8_COUNTER, 0                                                   ; Testa se o contador está em 1
        goto int8_ustring_loop                                                  ; Se não, repita o loop
        
        return                                                                  ; Retorna a subroutine
    
    int8_hex:                                                                   ; Subroutine para converter 8 bits em hex
                                                                                ; Valor deve ser carregado em INT8_STRING_VALUE
                                                                                ; FSR deve ser definido para o endereço de saída
                                                                                ; Tamanho resultante em INT8_STRING_LENGTH
                                                                                ; O buffer deve ter tamanho o suficiente para alocar a string (até 2 bytes)
                                                                                
        movf INT8_STRING_VALUE, 0                                               ; Move o valor a ser convertido para W
        movwf INDF                                                              ; Move W para o caractere 0
        incf FSR                                                                ; Incrementa o endereço
        movwf INDF                                                              ; Move W para o caractere 1
        decf FSR                                                                ; Decrementa o endereço
        
        movlw 2                                                                 ; Move 2 para W
        movwf INT8_STRING_LENGTH                                                ; Move W para o contador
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
        decfsz INT8_STRING_LENGTH                                               ; Decrementa o contador, pula a próxima instrução se o resultado for 0
        goto int8_hex_loop                                                      ; Realiza o loop novamente
        
        movlw 2                                                                 ; Move 2 para W
        movwf INT8_STRING_LENGTH                                                ; Move W para o comprimento da string
        
        return                                                                  ; Retorna a subroutine
    
    int8_binary:                                                                ; Subroutine para converter 8 bits em binário
                                                                                ; Valor deve ser carregado em INT8_STRING_VALUE
                                                                                ; FSR deve ser definido para o endereço de saída
                                                                                ; Tamanho resultante em INT8_STRING_LENGTH
                                                                                ; O buffer deve ter tamanho o suficiente para alocar a string (8 bytes)
                                                                                
        movlw 8                                                                 ; Move 8 para W
        movwf INT8_STRING_LENGTH                                                ; Move W para o comprimento da string
        int8_binary_loop:                                                       ; Loop de conversão em binário
            rlf INT8_STRING_VALUE                                               ; Move o valor a ser convertido para esquerda (bit no carry)
            
            movlw '0'                                                           ; Move o caractere '0' para W
            btfsc STATUS, 0                                                     ; Testa se o carry está ativado
            movlw '1'                                                           ; Se sim, move o caractere '1' para W
            
            movwf INDF                                                          ; Move W para o caractere da string atual
            incf FSR                                                            ; Incrementa o endereço atual
        decfsz INT8_STRING_LENGTH                                               ; Decrementa o comprimento da string, testa se zero
        goto int8_binary_loop                                                   ; Se não, repita o loop
        
        movlw 8                                                                 ; Move 8 para W
        movwf INT8_STRING_LENGTH                                                ; Move W para o comprimento da string
        
        return                                                                  ; Retorna a subroutine
    
    int8_pstring:                                                               ; Subroutine para converter string decimal em 8 bits
                                                                                ; Endereço da string deve ser carregada em FSR
                                                                                ; Comprimento da string deve ser definido em INT8_PARSE_LENGTH
                                                                                ; Resultado em INT8_PARSE_RESULT
                                                                                ; Código de erro retornado em W
                                                                                
        movf INT8_PARSE_LENGTH                                                  ; Compara o comprimento da string é zero
        btfsc STATUS, 2                                                         ; Testa o resultado
        retlw INT8_PARSE_CODE_EMPTY_STRING                                      ; Se sim, retorne o erro de string vazia
        
        clrf INT8_FLAGS                                                         ; Limpa as flags
        clrf INT8_PARSE_RESULT                                                  ; Limpa o resultado
        
        int8_pstring_loop_start:                                                ; Início do loop
            int8_equ 'F', INDF, 'L', '+'                                        ; Compara se o caractere atual é '+'
            btfsc STATUS, 2                                                     ; Testa o resultado
            goto int8_pstring_loop_start_sign_char                              ; Se sim, pule para o processamento de sinal
            
            int8_equ 'F', INDF, 'L', '-'                                        ; Compara se o caractere atual é '-'
            btfsc STATUS, 2                                                     ; Testa o resultado
            goto int8_pstring_loop_start_sign_char                              ; Se sim, pule para o processamento de sinal
            
            goto int8_pstring_loop                                              ; Se não, processe o loop normalmente
            
            int8_pstring_loop_start_sign_char:                                  ; Label para processamento de sinal
                decfsz INT8_PARSE_LENGTH, 0                                     ; Testa e compara se o comprimento da string é 1
                goto $+2                                                        ; Se não, pule a próxima instrução
                retlw INT8_PARSE_CODE_INVALID_CHARACTER                         ; Se sim, retorne erro de caractere inválido
                
                int8_equ 'F', INDF, 'L', '-'                                    ; Compara se o caractere atual é '-'
                btfsc STATUS, 2                                                 ; Testa o resultado
                bsf INT8_FLAGS, INT8_FLAG_PARSE_SIGN_BIT                        ; Se sim, ativa o sinal
                
                goto int8_pstring_loop_continue                                 ; Continua o loop
        int8_pstring_loop:                                                      ; Loop de parse
            movlw '0'                                                           ; Move o caractere '0' para W
            subwf INDF, 0                                                       ; Realiza caractere_atual - W e move para W
            movwf INT8_PARSE_DIGIT                                              ; Move W para o dígito de parse atual
            
            int8_sgeq 'F', INT8_PARSE_DIGIT, 'L', 0                             ; Compara dígito >= 0
            btfss STATUS, 2                                                     ; Testa o resultado
            retlw INT8_PARSE_CODE_INVALID_CHARACTER                             ; Se não, retorne erro de caractere inválido
            
            int8_sleq 'F', INT8_PARSE_DIGIT, 'L', 9                             ; Compara dígito <= 9
            btfss STATUS, 2                                                     ; Testa o resultado
            retlw INT8_PARSE_CODE_INVALID_CHARACTER                             ; Se não, retorne erro de caractere inválido
            
            
            bcf STATUS, 0                                                       ; Limpa o carry
            
                                                                                ; Multiplicação por 10 é
                                                                                ; x*8 + x*2 ou (x << 3) + (x << 1)
            rlf INT8_PARSE_RESULT                                               ; Move o resultado para esquerda
            btfsc STATUS, 0                                                     ; Testa se o carry foi ativado (overflow)
            retlw INT8_PARSE_CODE_INTEGER_TOO_LARGE                             ; Se sim, retorne erro de inteiro muito grande
            
            movf INT8_PARSE_RESULT, 0                                           ; Move o resultado para W
            
                                                                                ; (x << 2) + W
            rlf INT8_PARSE_RESULT                                               ; Move o resultado para esquerda
            btfsc STATUS, 0                                                     ; Testa se o carry foi ativado (overflow)
            retlw INT8_PARSE_CODE_INTEGER_TOO_LARGE                             ; Se sim, retorne erro de inteiro muito grande
            
            rlf INT8_PARSE_RESULT                                               ; Move o resultado para esquerda
            btfsc STATUS, 0                                                     ; Testa se o carry foi ativado (overflow)
            retlw INT8_PARSE_CODE_INTEGER_TOO_LARGE                             ; Se sim, retorne erro de inteiro muito grande
            
                                                                                ; x + W
            addwf INT8_PARSE_RESULT                                             ; Adiciona W ao resultado
            btfsc STATUS, 0                                                     ; Testa se o carry foi ativado (overflow)
            retlw INT8_PARSE_CODE_INTEGER_TOO_LARGE                             ; Se sim, retorne erro de inteiro muito grande
                                                                                
                                                                                ; Adiciona o dígito ao resultado
            movf INT8_PARSE_DIGIT, 0                                            ; Move o dígito para W
            addwf INT8_PARSE_RESULT                                             ; Adiciona W ao resultado
            btfsc STATUS, 0                                                     ; Testa se o carry foi ativado (overflow)
            retlw INT8_PARSE_CODE_INTEGER_TOO_LARGE                             ; Se sim, retorne erro de inteiro muito grande
                
        int8_pstring_loop_continue:                                             ; Label de continue do loop
        incf FSR                                                                ; Incrementa o endereço atual
        decfsz INT8_PARSE_LENGTH                                                ; Decrementa o comprimento da string, pula a próxima instrução se 0
        goto int8_pstring_loop                                                  ; Repete o loop
        
        int8_negateif INT8_PARSE_RESULT, INT8_FLAGS, INT8_FLAG_PARSE_SIGN_BIT   ; Negativa o resultado se o sinal foi ativado
        
        retlw INT8_PARSE_CODE_OK                                                ; Retorna o código de OK
#endif