#ifndef COMMANDS_INC
#define COMMANDS_INC
#include <xc.inc>
#include "uart.inc"
#include "crc.inc"
#include "int8.inc"
#include "int32.inc"
PSECT udata_bank1                                                               ; Banco 1         
    COMMANDS_W_REGISTER: DS 4                                                   ; Registrador W
    COMMANDS_A_REGISTER: DS 4                                                   ; Registrador A
    COMMANDS_B_REGISTER: DS 4                                                   ; Registrador B
    COMMANDS_M_REGISTER: DS 4                                                   ; Registrador M
    COMMANDS_MODE_COPY: DS 1                                                    ; Byte para guardar uma cópia temporária do registrador mode
    
    commands_copy_register MACRO registerFrom, registerTo                       ; Macro para copiar um registrador
        movf BANKMASK(registerFrom)+0, 0                                        ; Byte 0
        movwf BANKMASK(registerTo)+0                                            ;
        movf BANKMASK(registerFrom)+1, 0                                        ; Byte 1
        movwf BANKMASK(registerTo)+1                                            ;
        movf BANKMASK(registerFrom)+2, 0                                        ; Byte 2
        movwf BANKMASK(registerTo)+2                                            ;
        movf BANKMASK(registerFrom)+3, 0                                        ; Byte 3
        movwf BANKMASK(registerTo)+3                                            ;
    ENDM
    
PSECT udata_bank2                                                               ; Banco 2
    COMMANDS_ARGUMENT_LENGTH: DS 1                                              ; Comprimento do argumento
    COMMANDS_TEMP_FSR: DS 1                                                     ; Registrador para guardar o FSR temporariamente
    COMMANDS_RETURN_CODE: DS 1                                                  ; Registrador para guardar o código de retorno de um comando
    COMMANDS_MODE: DS 1                                                         ; Registrador para guardar o modo
    COMMANDS_MODE_TEMP: DS 1                                                    ; Registrador para guardar o modo (temporário)
    
    COMMANDS_MODE_8_BIT EQU 0                                                   ; Modo 8 bits
    COMMANDS_MODE_32_BIT EQU 1                                                  ; Modo 32 bits
    COMMANDS_MODE_UNSIGNED_BIT EQU 7                                            ; Modo unsigned
    
                                                                                ; Códigos de erro
    COMMANDS_CODE_INVALID_COMMAND EQU -1                                        ; Comando inválido
    COMMANDS_CODE_OK EQU 0                                                      ; OK!
    COMMANDS_CODE_NOT_IMPLEMENTED EQU 1                                         ; Não implementado
    COMMANDS_CODE_NO_ARGUMENTS EQU 2                                            ; Sem argumentos
    COMMANDS_CODE_INT_EMPTY EQU 3                                               ; String inteira vazia
    COMMANDS_CODE_INT_INVALID_CHAR EQU 4                                        ; String inteira com caractere inválido
    COMMANDS_CODE_INT_TOO_LARGE EQU 5                                           ; String inteira muito grande
    COMMANDS_CODE_TOO_MUCH_ARGUMENTS EQU 6                                      ; Muitos argumento
    COMMANDS_CODE_INVALID_REGISTER_NAME EQU 7                                   ; Nome de registrador inválido
    COMMANDS_CODE_DIVIDE_BY_ZERO EQU 8                                          ; Divisão por zero
    COMMANDS_CODE_INVALID_MODE EQU 9                                            ; Modo inválido
    
                                                                                ; CRC de comandos
    COMMANDS_CRC_EMPTY EQU 0x00                                                 ; Comando vazio/nop
    COMMANDS_CRC_CRC EQU 0xED                                                   ; Comando crc
    COMMANDS_CRC_ECHO EQU 0xA4                                                  ; Comando echo
    COMMANDS_CRC_LOAD EQU 0x5C                                                  ; Comando load
    COMMANDS_CRC_TO EQU 0x2E                                                    ; Comando to
    COMMANDS_CRC_FROM EQU 0x54                                                  ; Comando from
    COMMANDS_CRC_ADD EQU 0xB3                                                   ; Comando add
    COMMANDS_CRC_SUB EQU 0x38                                                   ; Comando sub
    COMMANDS_CRC_MUL EQU 0x69                                                   ; Comando mul
    COMMANDS_CRC_DIV EQU 0x8B                                                   ; Comando div
    COMMANDS_CRC_REM EQU 0xFD                                                   ; Comando rem
    COMMANDS_CRC_MODE EQU 0x99                                                  ; Comando mode
 
                                                                                ; CRCs do modos do comando mode
    COMMANDS_MODE_CRC_S8 EQU 0x3C                                               ; Signed 8 bits
    COMMANDS_MODE_CRC_U8 EQU 0x06                                               ; Unsigned 8 bits
    COMMANDS_MODE_CRC_S32 EQU 0x33                                              ; Signed 32 bits
    COMMANDS_MODE_CRC_U32 EQU 0xA5                                              ; Unsigned 32 bits
    
PSECT code                                                                      ; Início do código
 
    commands_read_whitespace_macro MACRO                                        ; Macro para ler whitespaces
        call commands_read_whitespace                                           ; Chama a subroutine de ler whitespaces
        andlw 0xFF                                                              ; Compara se o W é 0
        btfsc STATUS, 2                                                         ; Testa se é zero
        goto $+4                                                                ; Se sim, pule as próximas instruções
            movlw COMMANDS_CODE_NO_ARGUMENTS                                    ; Se não, mova o erro de sem argumentos para W
            movwf BANKMASK(COMMANDS_RETURN_CODE)                                ; Mova W para o código de retorno
            goto commands_command_finish                                        ; Termina o comando
    ENDM
    
    commands_too_much_arguments_check MACRO                                     ; Macro para checar se há mais argumentos
        movlw BANKMASK(UART_INPUT_BUFFER)                                       ; Move o endereço do input buffer para W
        subwf FSR, 0                                                            ; Realiza FSR - W = W
        subwf BANKMASK(UART_INPUT_LENGTH), 0                                    ; Realiza INPUT_LENGTH - W = W
        btfsc STATUS, 2                                                         ; Testa se o resultado é 0
        goto $+4                                                                ; Se sim, pula as próximas instruções
            movlw COMMANDS_CODE_TOO_MUCH_ARGUMENTS                              ; Se não, move o erro de muitos argumentos para W
            movwf BANKMASK(COMMANDS_RETURN_CODE)                                ; Move W para o código de retorno
            goto commands_command_finish                                        ; Termina o comando
    ENDM
    
    commands_if_command_goto MACRO crcValue, commandLabel                       ; Macro para pular para a label de um comando de acordo com o CRC
        movf CRC_VALUE, 0                                                       ; Move o CRC para W
        sublw crcValue                                                          ; Subtrai o W do CRC do comando
        btfsc STATUS, 2                                                         ; Testa se o resultado é 0
        goto commandLabel                                                       ; Se sim, vá para a label do comando
    ENDM
    
    commands_print_register MACRO registerAddress, registerLiteral              ; Macro para fazer print de um registrador
        BANKSEL UART_OUTPUT_BUFFER                                              ; Seleciona o banco do UART
        movlw registerLiteral                                                   ; Move o caractere do registrador ('a', 'b', 'm', 'w') para W
        movwf BANKMASK(UART_OUTPUT_BUFFER)+0                                    ; Move W para o buffer de saída + 0
        movlw ' '                                                               ; Move um espaço para W
        movwf BANKMASK(UART_OUTPUT_BUFFER)+1                                    ; Move W para o buffer de saída + 1
        
        movlw 2                                                                 ; Move 2 para W
        movwf BANKMASK(UART_OUTPUT_LENGTH)                                      ; Move W para o comprimento do buffer de saída
        addlw BANKMASK(UART_OUTPUT_BUFFER)                                      ; Adiciona o endereço do buffer de saída ao W
        movwf FSR                                                               ; Move W para o FSR
        
        BANKSEL COMMANDS_MODE                                                   ; Seleciona o banco do modo
        movf BANKMASK(COMMANDS_MODE), 0                                         ; Move o modo para W
        BANKSEL registerAddress                                                 ; Seleciona o banco do registrador
        movwf BANKMASK(COMMANDS_MODE_COPY)                                      ; Move para o registrador de cópia do modo
        
        btfss BANKMASK(COMMANDS_MODE_COPY), COMMANDS_MODE_8_BIT                 ; Testa se o modo 8 bits foi ativado
        goto $+7                                                                ; Se não, pule as próximas instruções
            movf BANKMASK(registerAddress)+3, 0                                 ; Mova o byte 3 para W
            movwf INT8_STRING_VALUE                                             ; Mova W para o registrador de conversão em decimal 8 bits
            btfss BANKMASK(COMMANDS_MODE_COPY), COMMANDS_MODE_UNSIGNED_BIT      ; Testa se o modo unsigned foi ativado
            call int8_sstring                                                   ; Se não, chame a subroutine signed
            btfsc BANKMASK(COMMANDS_MODE_COPY), COMMANDS_MODE_UNSIGNED_BIT      ; Testa se o modo unsigned foi ativado
            call int8_ustring                                                   ; Se sim, chame a subroutine unsigned
        
        btfss BANKMASK(COMMANDS_MODE_COPY), COMMANDS_MODE_32_BIT                ; Testa se o modo 32 bits foi ativado
        goto $+13                                                               ; Se não, pule as próximas instruções
            movf BANKMASK(registerAddress)+0, 0                                 ; Move o byte 0 para
            movwf INT32_STRING_VALUE+0                                          ; a conversão para string
            movf BANKMASK(registerAddress)+1, 0                                 ; Move o byte 1 para
            movwf INT32_STRING_VALUE+1                                          ; a conversão para string
            movf BANKMASK(registerAddress)+2, 0                                 ; Move o byte 2 para
            movwf INT32_STRING_VALUE+2                                          ; a conversão para string
            movf BANKMASK(registerAddress)+3, 0                                 ; Move o byte 3 para
            movwf INT32_STRING_VALUE+3                                          ; a conversão para string
            btfss BANKMASK(COMMANDS_MODE_COPY), COMMANDS_MODE_UNSIGNED_BIT      ; Testa se o modo unsigned foi ativado 
            call int32_sstring                                                  ; Se não, chame a subroutine signed
            btfsc BANKMASK(COMMANDS_MODE_COPY), COMMANDS_MODE_UNSIGNED_BIT      ; Testa se o modo unsigned foi ativado
            call int32_ustring                                                  ; Se sim, chame a subroutine unsigned
        
        btfsc BANKMASK(COMMANDS_MODE_COPY), COMMANDS_MODE_8_BIT                 ; Testa se o modo 8 bits foi ativado
        movf INT8_STRING_LENGTH, 0                                              ; Move o comprimento da string gerada (8 bits) para W
        btfsc BANKMASK(COMMANDS_MODE_COPY), COMMANDS_MODE_32_BIT                ; Testa se o modo 32 bits foi ativado
        movf INT32_STRING_LENGTH, 0                                             ; Move o comprimento da string gerada (32 bits) para W
        
        BANKSEL UART_OUTPUT_LENGTH                                              ; Seleciona o banco do UART
        addwf BANKMASK(UART_OUTPUT_LENGTH)                                      ; Adiciona W ao comprimento do buffer de saída
        
        goto commands_command_finish                                            ; Termina o comando
    ENDM
    
    commands_init:                                                              ; Subroutine para inicializar os comandos
        BANKSEL COMMANDS_MODE                                                   ; Seleciona o banco do modo
        clrf BANKMASK(COMMANDS_MODE)                                            ; Limpa o modo
        bsf BANKMASK(COMMANDS_MODE), COMMANDS_MODE_8_BIT                        ; Seleciona o modo 8 bits
        
        BANKSEL COMMANDS_W_REGISTER                                             ; Seleciona o banco dos registradores
        
        commands_init_clear_32bit MACRO register                                ; Macro para limpar 32 bits
            clrf register+0                                                     ; Limpa o byte 0
            clrf register+1                                                     ; Limpa o byte 1
            clrf register+2                                                     ; Limpa o byte 2
            clrf register+3                                                     ; Limpa o byte 3
        ENDM
        
        commands_init_clear_32bit BANKMASK(COMMANDS_W_REGISTER)                 ; Limpa o registrador W
        commands_init_clear_32bit BANKMASK(COMMANDS_A_REGISTER)                 ; Limpa o registrador A
        commands_init_clear_32bit BANKMASK(COMMANDS_B_REGISTER)                 ; Limpa o registrador B
        commands_init_clear_32bit BANKMASK(COMMANDS_M_REGISTER)                 ; Limpa o registrador M
        
        return                                                                  ; Retorna a subroutine
    
    commands_command_finish:                                                    ; Subroutine para finalizar o comando
        BANKSEL COMMANDS_RETURN_CODE                                            ; Seleciona o banco do código de retorno
        movf BANKMASK(COMMANDS_RETURN_CODE)                                     ; Compara se o código de retorno é 0
        btfsc STATUS, 2                                                         ; Testa
        goto commands_command_finish_no_error                                   ; Se sim, vá para a label de sem erro
            movf BANKMASK(COMMANDS_RETURN_CODE), 0                              ; Se não, mova o código de retorno para W
            sublw COMMANDS_CODE_INVALID_COMMAND                                 ; Subtrai o código de comando inválido
            btfss STATUS, 2                                                     ; Testa se o resultado é 0
            goto commands_command_finish_generic_error                          ; Se não, vá para a label de erro genérico
            goto commands_command_finish_invalid_command                        ; Se sim, vá para a label de comando inválido
            commands_command_finish_generic_error:                              ; Label de erro genérico
    
                                                                                ; Insere "Error " no buffer de saída
                movlw 'E'
                movwf BANKMASK(UART_OUTPUT_BUFFER)+0
                movlw 'r'
                movwf BANKMASK(UART_OUTPUT_BUFFER)+1
                movlw 'r'
                movwf BANKMASK(UART_OUTPUT_BUFFER)+2
                movlw 'o'
                movwf BANKMASK(UART_OUTPUT_BUFFER)+3
                movlw 'r'
                movwf BANKMASK(UART_OUTPUT_BUFFER)+4
                movlw ' '
                movwf BANKMASK(UART_OUTPUT_BUFFER)+5
                
                movlw 6                                                         ; Move 6 para W
                movwf BANKMASK(UART_OUTPUT_LENGTH)                              ; Move W para o comprimento do buffer de saída
                
                BANKISEL UART_OUTPUT_BUFFER                                     ; Seleciona o buffer de saída para acesso indireto
                movlw BANKMASK(UART_OUTPUT_BUFFER)+6                            ; Move o endereço do buffer de saída + 6 para W
                movwf FSR                                                       ; Move W para FSR
                
                movf BANKMASK(COMMANDS_RETURN_CODE), 0                          ; Move o código de retorno para W
                movwf INT8_STRING_VALUE                                         ; Move W para ser convertido em string
                call int8_sstring                                               ; Chama a subroutine de conversão unsigned
                
                movf INT8_STRING_LENGTH, 0                                      ; Move o comprimento da string para W
                addwf BANKMASK(UART_OUTPUT_LENGTH)                              ; Adiciona W ao comprimento do buffer de saída
                
                goto commands_command_finish_no_error                           ; Vá para a label de fim
            commands_command_finish_invalid_command:                            ; Label de erro de comando inválido
                                                                                ; Move "No cmd" para o buffer de saída
                movlw 'N'
                movwf BANKMASK(UART_OUTPUT_BUFFER)+0
                movlw 'o'
                movwf BANKMASK(UART_OUTPUT_BUFFER)+1
                movlw ' '
                movwf BANKMASK(UART_OUTPUT_BUFFER)+2
                movlw 'c'
                movwf BANKMASK(UART_OUTPUT_BUFFER)+3
                movlw 'm'
                movwf BANKMASK(UART_OUTPUT_BUFFER)+4
                movlw 'd'
                movwf BANKMASK(UART_OUTPUT_BUFFER)+5
                
                movlw 6                                                         ; Move 6 para W
                movwf BANKMASK(UART_OUTPUT_LENGTH)                              ; Move W para o comprimento do buffer de saída
                
                goto commands_command_finish_no_error                           ; Vá para a label de fim
        commands_command_finish_no_error:
        movlw UART_STATE_SEND_LF0                                               ; Move o estado de envio para W
        movwf BANKMASK(UART_STATE)                                              ; Move W para o estado do UART
        return                                                                  ; Retorna a subroutine
    
    commands_mode_command:                                                      ; Comando mode
                                                                                ; Uso: mode u8/s8/u32/s32
                                                                                ; ou apenas "mode" para mostrar o modo atual
        call commands_read_whitespace                                           ; Lê whitespaces
        andlw 0xFF                                                              ; Compara o retorno
        btfsc STATUS, 2                                                         ; Testa se é 0
        goto commands_mode_command_not_empty                                    ; Se sim, pule para a label de modo não vazio
            btfsc BANKMASK(COMMANDS_MODE), COMMANDS_MODE_8_BIT                  ; Se não, testa se o modo atual é 8 bits
            goto commands_mode_command_mode_is_8                                ; Se sim, pule para a label de modo 8
            
            btfsc BANKMASK(COMMANDS_MODE), COMMANDS_MODE_32_BIT                 ; Testa se o modo atual é 32 bits
            goto commands_mode_command_mode_is_32                               ; Se sim, pule para a label de modo 32
            
            commands_mode_command_mode_is_8:                                    ; Label de modo 8 bits
                btfss BANKMASK(COMMANDS_MODE), COMMANDS_MODE_UNSIGNED_BIT       ; Testa se o unsigned está ativado
                goto commands_mode_command_s8                                   ; Se não, vá para o modo signed
                goto commands_mode_command_u8                                   ; Se sim, vá para o modo unsigned
            commands_mode_command_mode_is_32:
                btfss BANKMASK(COMMANDS_MODE), COMMANDS_MODE_UNSIGNED_BIT       ; Testa se o unsigned está ativado
                goto commands_mode_command_s32                                  ; Se não, vá para o modo signed
                goto commands_mode_command_u32                                  ; Se sim, vá para o modo unsigned
        commands_mode_command_not_empty:                                        ; Label de comando não vazio
        
        call commands_read_argument                                             ; Chama a subroutine de leitura de argumento
        
        clrf CRC_VALUE                                                          ; Limpa o valor CRC atual
        
        commands_mode_command_loop:                                             ; Loop de cálculo do CRC
            movf INDF, 0                                                        ; Move o caractere atual para W
            xorwf CRC_VALUE                                                     ; CRC_VALUE = W XOR CRC_VALUE
            call compute_crc                                                    ; Chama a subroutine de cálculo do CRC
            
            incf FSR                                                            ; Incrementa o FSR
        decfsz BANKMASK(COMMANDS_ARGUMENT_LENGTH)                               ; Decrementa o comprimento do argumento, pula se 0
        goto commands_mode_command_loop                                         ; Repete o loop
        
        commands_too_much_arguments_check                                       ; Realiza a checagem de muitos argumentos
        
        movf BANKMASK(COMMANDS_MODE), 0                                         ; Move o modo para W
        movwf BANKMASK(COMMANDS_MODE_TEMP)                                      ; Move W para o modo temporário
        
        clrf BANKMASK(COMMANDS_MODE)                                            ; Limpa o modo atual
        
                                                                                ; Checa os modos de acordo com o CRC calculado
                                                                                ; Modo s8
        commands_if_command_goto COMMANDS_MODE_CRC_S8, commands_mode_command_s8
                                                                                ; Modo u8
        commands_if_command_goto COMMANDS_MODE_CRC_U8, commands_mode_command_u8
        
                                                                                ; Modo s32
        commands_if_command_goto COMMANDS_MODE_CRC_S32, commands_mode_command_s32
                                                                                ; Modo u32
        commands_if_command_goto COMMANDS_MODE_CRC_U32, commands_mode_command_u32
        
        goto commands_mode_command_invalid_mode                                 ; Se nenhum modo foi selecionado, vá para o modo inválido
        
        commands_mode_command_u8:                                               ; Label de modo u8
            bsf BANKMASK(COMMANDS_MODE), COMMANDS_MODE_UNSIGNED_BIT             ; Ativa o unsigned
            movlw 'u'                                                           ; Move 'u' para W
        commands_mode_command_s8:                                               ; Label de modo s8
            bsf BANKMASK(COMMANDS_MODE), COMMANDS_MODE_8_BIT                    ; Ativa o modo 8 bits
            btfss BANKMASK(COMMANDS_MODE), COMMANDS_MODE_UNSIGNED_BIT           ; Testa se o unsigned foi ativado
            movlw 's'                                                           ; Se não, mova 's' para W
            movwf BANKMASK(UART_OUTPUT_BUFFER)+0                                ; Mova W para o endereço do buffer de saída + 0
            movlw '8'                                                           ; Move '8' para W
            movwf BANKMASK(UART_OUTPUT_BUFFER)+1                                ; Mova W para o endereço do buffer de saída + 1
            movlw 2                                                             ; Move 2 para W
            movwf BANKMASK(UART_OUTPUT_LENGTH)                                  ; Move W para o comprimento do buffer de saída
            goto commands_command_finish                                        ; Termina o comando
            
        commands_mode_command_u32:                                              ; Label de modo u32
            bsf BANKMASK(COMMANDS_MODE), COMMANDS_MODE_UNSIGNED_BIT             ; Ativa o unsigned
            movlw 'u'                                                           ; Move 'u' para W
        commands_mode_command_s32:                                              ; Label de modo s32
            bsf BANKMASK(COMMANDS_MODE), COMMANDS_MODE_32_BIT                   ; Ativa o modo 32 bits
            btfss BANKMASK(COMMANDS_MODE), COMMANDS_MODE_UNSIGNED_BIT           ; Testa se o unsigned foi ativado
            movlw 's'                                                           ; Move 's' para W
            movwf BANKMASK(UART_OUTPUT_BUFFER)+0                                ; Mova W para o endereço do buffer de saída + 0
            movlw '3'                                                           ; Move '3' para W
            movwf BANKMASK(UART_OUTPUT_BUFFER)+1                                ; Mova W para o endereço do buffer de saída + 1
            movlw '2'                                                           ; Move '2' para W
            movwf BANKMASK(UART_OUTPUT_BUFFER)+2                                ; Mova W para o endereço do buffer de saída + 2
            movlw 3                                                             ; Move 3 para W
            movwf BANKMASK(UART_OUTPUT_LENGTH)                                  ; Move W para o comprimento do buffer de saída
            goto commands_command_finish                                        ; Termina o comando
        
        commands_mode_command_invalid_mode:                                     ; Label para modo inválido
            movf BANKMASK(COMMANDS_MODE_TEMP), 0                                ; Move o modo temp para W
            movwf BANKMASK(COMMANDS_MODE)                                       ; Move W para o modo (restaura o modo para o estado anterior)
            movlw COMMANDS_CODE_INVALID_MODE                                    ; Move o código de erro de modo inválido para W
            movwf BANKMASK(COMMANDS_RETURN_CODE)                                ; Move W para o código de retorno
            goto commands_command_finish                                        ; Termina o comando
    
    commands_print_register_w:                                                  ; Label para fazer print do registrador W
        commands_print_register COMMANDS_W_REGISTER, 'w'                        ; Print do registrador W
    
    commands_print_register_a:                                                  ; Label para fazer print do registrador A
        commands_print_register COMMANDS_A_REGISTER, 'a'                        ; Print do registrador A
    
    commands_print_register_b:                                                  ; Label para fazer print do registrador B
        commands_print_register COMMANDS_B_REGISTER, 'b'                        ; Print do registrador B
    
    commands_print_register_m:                                                  ; Label para fazer print do registrador M
        commands_print_register COMMANDS_M_REGISTER, 'm'                        ; Print do registrador M
    
    commands_add_command:                                                       ; Comando add
                                                                                ; Sem argumentos, realiza W = A + B e faz print do W
                                                                                
        commands_too_much_arguments_check                                       ; Checa se há mais argumentos
        
        btfsc BANKMASK(COMMANDS_MODE), COMMANDS_MODE_8_BIT                      ; Testa se o modo 8 bits está ativado
        goto commands_add_command_8                                             ; Se sim, vá para a label de 8 bits
        
        btfsc BANKMASK(COMMANDS_MODE), COMMANDS_MODE_32_BIT                     ; Testa se o modo 32 bits está ativado
        goto commands_add_command_32                                            ; Se sim, vá para a label de 32 bits
        
        commands_add_command_8:                                                 ; Label de 8 bits
            BANKSEL COMMANDS_A_REGISTER                                         ; Seleciona o banco dos registradores
            movf BANKMASK(COMMANDS_A_REGISTER)+3, 0                             ; Move o registrador A para W
            addwf BANKMASK(COMMANDS_B_REGISTER)+3, 0                            ; W = W + B
            movwf BANKMASK(COMMANDS_W_REGISTER)+3                               ; Move W para o registrador W
            goto commands_print_register_w                                      ; Print do registrador W
        commands_add_command_32:                                                ; Label de 32 bits
            BANKSEL COMMANDS_A_REGISTER                                         ; Seleciona o banco dos registradores
                                                                                ; Move o registrador B para W
            int32_mov BANKMASK(COMMANDS_B_REGISTER), BANKMASK(COMMANDS_W_REGISTER)
                                                                                ; Adiciona A ao W com o resultado em W
            int32_add BANKMASK(COMMANDS_A_REGISTER), BANKMASK(COMMANDS_W_REGISTER), 1
            goto commands_print_register_w                                      ; Print do registrador W
        
    commands_sub_command:                                                       ; Comando sub
                                                                                ; Sem argumentos, realiza W = A - B e faz print do W
                                                                                
        commands_too_much_arguments_check                                       ; Checa se há mais argumentos
        
        btfsc BANKMASK(COMMANDS_MODE), COMMANDS_MODE_8_BIT                      ; Testa se o modo 8 bits está ativado
        goto commands_sub_command_8                                             ; Se sim, vá para a label de 8 bits
        
        btfsc BANKMASK(COMMANDS_MODE), COMMANDS_MODE_32_BIT                     ; Testa se o modo 32 bits está ativado
        goto commands_sub_command_32                                            ; Se sim, vá para a label de 32 bits
        
        commands_sub_command_8:                                                 ; Label de 8 bits
            BANKSEL COMMANDS_A_REGISTER                                         ; Seleciona o banco dos registradores
            movf BANKMASK(COMMANDS_B_REGISTER)+3, 0                             ; Move o registrador B para W
            subwf BANKMASK(COMMANDS_A_REGISTER)+3, 0                            ; W = A - W
            movwf BANKMASK(COMMANDS_W_REGISTER)+3                               ; Move W para o registrador W
            goto commands_print_register_w                                      ; Print do registrador W
        commands_sub_command_32:                                                ; Label de 32 bits
            BANKSEL COMMANDS_A_REGISTER                                         ; Seleciona o banco dos registradores
            int32_mov BANKMASK(COMMANDS_A_REGISTER), BANKMASK(COMMANDS_W_REGISTER)
                                                                                ; Move o registrador A para W
            int32_sub BANKMASK(COMMANDS_W_REGISTER), BANKMASK(COMMANDS_B_REGISTER), 1
                                                                                ; Subtrai W do B com o resultado em W
            goto commands_print_register_w                                      ; Print do registrador W
        
    commands_mul_command:                                                       ; Comando mul
                                                                                ; Sem argumentos, realiza W = A * B e faz print do W
                                                                                
        commands_too_much_arguments_check                                       ; Checa se há mais argumentos
        
        btfsc BANKMASK(COMMANDS_MODE), COMMANDS_MODE_8_BIT                      ; Testa se o modo 8 bits está ativado
        goto commands_mul_command_8                                             ; Se sim, vá para a label de 8 bits
        
        btfsc BANKMASK(COMMANDS_MODE), COMMANDS_MODE_32_BIT                     ; Testa se o modo 32 bits está ativado
        goto commands_mul_command_32                                            ; Se sim, vá para a label de 32 bits
        
        commands_mul_command_8:                                                 ; Label de 8 bits
            BANKSEL COMMANDS_A_REGISTER                                         ; Seleciona o banco dos registradores
            movf BANKMASK(COMMANDS_A_REGISTER)+3, 0                             ; Move A para W
            movwf INT8_MULTIPLICAND                                             ; Move W para o multiplicando
            movf BANKMASK(COMMANDS_B_REGISTER)+3, 0                             ; Move B para W
            movwf INT8_MULTIPLICATOR                                            ; Move W para o multiplicador
            call int8_mul                                                       ; Chama a multiplicação 8 bits
            
            movf INT8_PRODUCT, 0                                                ; Move o produto para W
            movwf BANKMASK(COMMANDS_W_REGISTER)+3                               ; Move W para o registrador W
            goto commands_print_register_w                                      ; Print do registrador W
        commands_mul_command_32:                                                ; Label de 32 bits
            BANKSEL COMMANDS_A_REGISTER                                         ; Seleciona o banco dos registradores
            int32_mov BANKMASK(COMMANDS_A_REGISTER), INT32_MULTIPLICAND         ; Move A para o multiplicando
            int32_mov BANKMASK(COMMANDS_B_REGISTER), INT32_MULTIPLICATOR        ; Move B para o multiplicador
            call int32_mul
            
            int32_mov INT32_PRODUCT, BANKMASK(COMMANDS_W_REGISTER)              ; Move o produto para o registrador W
            goto commands_print_register_w                                      ; Print do registrador W
    
    commands_rem_command:                                                       ; Comando rem
                                                                                ; Sem argumentos, W = A % B (resto de divisão) e realiza print do W
                                                                                
        movlw 1                                                                 ; Move 1 para W
        movwf BANKMASK(COMMANDS_MODE_TEMP)                                      ; Move W para mode temp (usado temporariamente para guardar que o resto foi ativado)
        goto commands_rem_command_div                                           ; Vai para o comando de divisão
    
    commands_div_command:                                                       ; Comando div
                                                                                ; Sem argumento, W = A / B e realiza print do W
                                                                                
        clrf BANKMASK(COMMANDS_MODE_TEMP)                                       ; Limpa o mode temp (não é resto de divisão)
        commands_rem_command_div:                                               ; Label para resto de divisão
        
        commands_too_much_arguments_check                                       ; Checa se há mais argumentos
        
        btfsc BANKMASK(COMMANDS_MODE), COMMANDS_MODE_8_BIT                      ; Testa se o modo 8 bits está ativado
        goto commands_div_command_8                                             ; Se sim, vá para a divisão 8 bits
        
        btfsc BANKMASK(COMMANDS_MODE), COMMANDS_MODE_32_BIT                     ; Testa se o modo 32 bits está ativado
        goto commands_div_command_32                                            ; Se sim, vá para a divisão 32 bits
        
        commands_div_command_8:                                                 ; Divisão 8 bits
            BANKSEL COMMANDS_A_REGISTER                                         ; Seleciona o banco dos registradores
            movf BANKMASK(COMMANDS_A_REGISTER)+3, 0                             ; Move A para W
            movwf INT8_DIVIDEND                                                 ; Move W para o dividendo
            movf BANKMASK(COMMANDS_B_REGISTER)+3, 0                             ; Move B para W
            movwf INT8_DIVISOR                                                  ; Move W para o divisor
            
            BANKSEL COMMANDS_MODE                                               ; Seleciona o banco do modo do comando
            btfss BANKMASK(COMMANDS_MODE), COMMANDS_MODE_UNSIGNED_BIT           ; Testa se o unsigned foi ativado
            call int8_sdiv                                                      ; Se não, chame a subroutine de divisão signed
            btfsc BANKMASK(COMMANDS_MODE), COMMANDS_MODE_UNSIGNED_BIT           ; Testa se o unsigned foi ativado
            call int8_udiv                                                      ; Se sim, chame a subroutine de divisão unsigned
            
            andlw 0xFF                                                          ; Testa o retorno
            btfss STATUS, 2                                                     ; Compara o resultado
            goto commands_div_command_error                                     ; Se o retorno é 1 (divisão por zero), vá para a label de erro
            
            movf INT8_QUOTIENT, 0                                               ; Move o quociente para W
            btfsc BANKMASK(COMMANDS_MODE_TEMP), 0                               ; Testa se o resto foi ativado
            movf INT8_REMAINDER, 0                                              ; Se sim, move o resto para W
            
            BANKSEL COMMANDS_W_REGISTER                                         ; Seleciona o banco dos registradores
            movwf BANKMASK(COMMANDS_W_REGISTER)+3                               ; Move W para o registrador W
            goto commands_print_register_w                                      ; Print do W
        commands_div_command_32:                                                ; Divisão 32 bits
            BANKSEL COMMANDS_A_REGISTER                                         ; Seleciona o banco dos registradores
            int32_mov BANKMASK(COMMANDS_A_REGISTER), INT32_DIVIDEND             ; Move A para o dividendo
            int32_mov BANKMASK(COMMANDS_B_REGISTER), INT32_DIVISOR              ; Move B para o divisor
            
            BANKSEL COMMANDS_MODE                                               ; Seleciona o banco do modo do comando
            btfss BANKMASK(COMMANDS_MODE), COMMANDS_MODE_UNSIGNED_BIT           ; Testa se o unsigned foi ativado
            call int32_sdiv                                                     ; Se não, chame a subroutine de divisão signed
            btfsc BANKMASK(COMMANDS_MODE), COMMANDS_MODE_UNSIGNED_BIT           ; Testa se o unsigned foi ativado
            call int32_udiv                                                     ; Se sim, chame a subroutine de divisão unsigned
            
            andlw 0xFF                                                          ; Testa o retorno
            btfss STATUS, 2                                                     ; Compara o resultado
            goto commands_div_command_error                                     ; Se o retorno é 1 (divisão por zero), vá para a label de erro
            
            btfsc BANKMASK(COMMANDS_MODE_TEMP), 0                               ; Testa se o resto foi ativado
            goto commands_div_command_32_is_rem                                 ; Se sim, vá para a label de resto
            goto commands_div_command_32_is_div                                 ; Se não, vá para a label de divisão
            commands_div_command_32_is_rem:                                     ; Label de resto
                BANKSEL COMMANDS_W_REGISTER                                     ; Seleciona o banco dos registradores
                int32_mov INT32_REMAINDER, BANKMASK(COMMANDS_W_REGISTER)        ; Move o resto para W
                goto commands_print_register_w                                  ; Print do W
            commands_div_command_32_is_div:                                     ; Label de divisão
                BANKSEL COMMANDS_W_REGISTER                                     ; Seleciona o banco dos registradores
                int32_mov INT32_QUOTIENT, BANKMASK(COMMANDS_W_REGISTER)         ; Move o quociente para W
                goto commands_print_register_w                                  ; Print do W
        commands_div_command_error:                                             ; Label de erro (divisão por zero)
            BANKSEL COMMANDS_RETURN_CODE                                        ; Seleciona o banco do código de retorno
            movlw COMMANDS_CODE_DIVIDE_BY_ZERO                                  ; Move o erro de divisão por zero para W
            movwf BANKMASK(COMMANDS_RETURN_CODE)                                ; Move W para o código de retorno
            goto commands_command_finish                                        ; Termina o comando
    
    commands_from_command:                                                      ; Comando from
                                                                                ; Uso: from a/b/m
                                                                                ; Move o registrador do argumento para W
                                                                                
        commands_read_whitespace_macro                                          ; Lê whitespaces
        call commands_read_argument                                             ; Lê um argumento
        
        decfsz BANKMASK(COMMANDS_ARGUMENT_LENGTH), 0                            ; Decrementa o comprimento do argumento, pula se 0, resultado em W
        goto commands_from_command_length_not_one                               ; Se o comprimento não é 1, vá para a label de não um
        goto commands_from_command_length_is_one                                ; Se o comprimento é 1, vá para a label de um
        commands_from_command_length_not_one:                                   ; Label de não um
            movlw COMMANDS_CODE_INVALID_REGISTER_NAME                           ; Move o erro de nome de registrador inválido para W
            movwf BANKMASK(COMMANDS_RETURN_CODE)                                ; Move W para o código de retorno
            goto commands_command_finish                                        ; Termina o comando
        commands_from_command_length_is_one:                                    ; Label de um
        
        incf FSR                                                                ; Incrementa FSR
        commands_too_much_arguments_check                                       ; Checa se há mais argumentos
        decf FSR                                                                ; Decrementa FSR
        
        int8_equ 'F', INDF, 'L', 'a'                                            ; Compara se o caractere atual é 'a'
        btfss STATUS, 2                                                         ; Testa o resultado
        goto commands_from_command_not_a                                        ; Se não, vá para a label de não A
            BANKSEL COMMANDS_W_REGISTER                                         ; Seleciona o banco dos registradores
            commands_copy_register COMMANDS_A_REGISTER, COMMANDS_W_REGISTER     ; Copia o registrador A para W
            goto commands_print_register_w                                      ; Print do W
        commands_from_command_not_a:                                            ; Label de não A
        
        int8_equ 'F', INDF, 'L', 'b'                                            ; Compara se o caractere atual é 'b'
        btfss STATUS, 2                                                         ; Testa o resultado
        goto commands_from_command_not_b                                        ; Se não, vá para a label de não B
            BANKSEL COMMANDS_W_REGISTER                                         ; Seleciona o banco dos registradores
            commands_copy_register COMMANDS_B_REGISTER, COMMANDS_W_REGISTER     ; Copia o registrador B para W
            goto commands_print_register_w                                      ; Print do W
        commands_from_command_not_b:                                            ; Label de não B
        
        int8_equ 'F', INDF, 'L', 'm'                                            ; Compara se o caractere atual é 'm'
        btfss STATUS, 2                                                         ; Testa o resultado
        goto commands_from_command_not_m                                        ; Se não, vá para a label de não M
            BANKSEL COMMANDS_W_REGISTER                                         ; Seleciona o banco dos registradores
            commands_copy_register COMMANDS_M_REGISTER, COMMANDS_W_REGISTER     ; Copia o registrador M para W
            goto commands_print_register_w                                      ; Print do W
        commands_from_command_not_m:                                            ; Label de não M
        
        goto commands_from_command_length_not_one                               ; Caso nenhuma condição seja atendida, vá para a label de comprimento não um
    
    commands_to_command:                                                        ; Comando to
                                                                                ; Uso: to a/b/m
                                                                                ; Move w para o registrador do argumento
                                                                                
        commands_read_whitespace_macro                                          ; Lê whitespaces
        call commands_read_argument                                             ; Lê um argumento
        
        decfsz BANKMASK(COMMANDS_ARGUMENT_LENGTH), 0                            ; Decrementa o comprimento do argumento, pula se 0, resultado em W
        goto commands_to_command_length_not_one                                 ; Se o comprimento não é 1, vá para a label de não um
        goto commands_to_command_length_is_one                                  ; Se o comprimento é 1, vá para a label de um
        commands_to_command_length_not_one:                                     ; Label de não um
            movlw COMMANDS_CODE_INVALID_REGISTER_NAME                           ; Move o erro de nome de registrador inválido para W
            movwf BANKMASK(COMMANDS_RETURN_CODE)                                ; Move W para o código de retorno
            goto commands_command_finish                                        ; Termina o comando
        commands_to_command_length_is_one:                                      ; Label de um
        
        incf FSR                                                                ; Incrementa FSR
        commands_too_much_arguments_check                                       ; Checa se há mais argumentos
        decf FSR                                                                ; Decrementa FSR
        
        int8_equ 'F', INDF, 'L', 'a'                                            ; Compara se o caractere atual é 'a'
        btfss STATUS, 2                                                         ; Testa o resultado
        goto commands_to_command_not_a                                          ; Se não, vá para a label de não A
            BANKSEL COMMANDS_W_REGISTER                                         ; Seleciona o banco dos registradores
            commands_copy_register COMMANDS_W_REGISTER, COMMANDS_A_REGISTER     ; Copia o registrador W para W
            goto commands_print_register_a                                      ; Print do A
        commands_to_command_not_a:                                              ; Label de não A
    
        int8_equ 'F', INDF, 'L', 'b'                                            ; Compara se o caractere atual é 'b'
        btfss STATUS, 2                                                         ; Testa o resultado
        goto commands_to_command_not_b                                          ; Se não, vá para a label de não B
            BANKSEL COMMANDS_W_REGISTER                                         ; Seleciona o banco dos registradores
            commands_copy_register COMMANDS_W_REGISTER, COMMANDS_B_REGISTER     ; Copia o registrador W para B
            goto commands_print_register_b                                      ; Print do B
        commands_to_command_not_b:                                              ; Label de não B
        
        int8_equ 'F', INDF, 'L', 'm'                                            ; Compara se o caractere atual é 'm'
        btfss STATUS, 2                                                         ; Testa o resultado
        goto commands_to_command_not_m                                          ; Se não, vá para a label de não M
            BANKSEL COMMANDS_W_REGISTER                                         ; Seleciona o banco dos registradores
            commands_copy_register COMMANDS_W_REGISTER, COMMANDS_M_REGISTER     ; Copia o registrador W para M
            goto commands_print_register_m                                      ; Print do M
        commands_to_command_not_m:                                              ; Label de não M
        
        goto commands_to_command_length_not_one                                 ; Caso nenhuma condição seja atendida, vá para a label de comprimento não um
    
    commands_load_command:                                                      ; Comando load
                                                                                ; Uso: load <valor>
                                                                                ; Carrega um valor no registrador W
                                                                                
        commands_read_whitespace_macro                                          ; Lê whitespaces
        call commands_read_argument                                             ; Lê um argumento
        
        btfss BANKMASK(COMMANDS_MODE), COMMANDS_MODE_8_BIT                      ; Testa se o modo 8 bits está ativado
        goto commands_load_command_not_8                                        ; Se não, vá para a label de não ativado
            movf BANKMASK(COMMANDS_ARGUMENT_LENGTH), 0                          ; Se sim, mova o comprimento do argumento para W
            movwf INT8_PARSE_LENGTH                                             ; Move W para o comprimento da string a ser lida
            call int8_pstring                                                   ; Chama a conversão de string para 8 bits
        commands_load_command_not_8:                                            ; Label de não ativado
        
        btfss BANKMASK(COMMANDS_MODE), COMMANDS_MODE_32_BIT                     ; Testa se o modo 32 bits está ativado
        goto commands_load_command_not_32                                       ; Se não, vá para a label de não ativado
            movf BANKMASK(COMMANDS_ARGUMENT_LENGTH), 0                          ; Se sim, mova o comprimento do argumento para W
            movwf INT32_PARSE_LENGTH                                            ; Move W para o comprimento da string a ser lida
            call int32_pstring                                                  ; Chama a conversão de string para 32 bits
        commands_load_command_not_32:                                           ; Label de não ativado
        
        movwf BANKMASK(COMMANDS_RETURN_CODE)                                    ; Move o retorno da subroutine para o código de retorno
        movf BANKMASK(COMMANDS_RETURN_CODE)                                     ; Compara se o retorno é 0
        btfsc STATUS, 2                                                         ; Testa o resultado
        goto commands_load_command_no_error                                     ; Se sim, vá para a label de sem erro
            movlw COMMANDS_CODE_INT_EMPTY - 1                                   ; Se não, mova o código de inteiro vazio - 1 para W
            addwf BANKMASK(COMMANDS_RETURN_CODE)                                ; Adicione W ao código de retorno
            goto commands_command_finish                                        ; Termina o comando
        commands_load_command_no_error:                                         ; Label de sem erro
        
        commands_too_much_arguments_check                                       ; Checa se há mais argumentos
        
        btfss BANKMASK(COMMANDS_MODE), COMMANDS_MODE_8_BIT                      ; Testa se o modo 8 bits está ativado
        goto commands_load_command_not_mov_8                                    ; Se não, vá para a label de não ativado
            BANKSEL COMMANDS_W_REGISTER                                         ; Seleciona o banco dos registradores
            movf INT8_PARSE_RESULT, 0                                           ; Move o resultado do parse para W
            movwf BANKMASK(COMMANDS_W_REGISTER)+3                               ; Move W para o registrador W
            
            goto commands_print_register_w                                      ; Print do W
        commands_load_command_not_mov_8:                                        ; Label de não ativado
    
        btfss BANKMASK(COMMANDS_MODE), COMMANDS_MODE_32_BIT                     ; Testa se o modo 32 bits está ativado
        goto commands_load_command_not_mov_32                                   ; Se não, vá para a label de não ativado
            BANKSEL COMMANDS_W_REGISTER                                         ; Seleciona o banco dos registradores
            movf INT32_PARSE_RESULT+0, 0                                        ; Move o byte 0 do resultado do parse para W
            movwf BANKMASK(COMMANDS_W_REGISTER)+0                               ; Move W para o byte 0 do registrador W
            movf INT32_PARSE_RESULT+1, 0                                        ; Move o byte 1 do resultado do parse para W
            movwf BANKMASK(COMMANDS_W_REGISTER)+1                               ; Move W para o byte 1 do registrador W
            movf INT32_PARSE_RESULT+2, 0                                        ; Move o byte 2 do resultado do parse para W
            movwf BANKMASK(COMMANDS_W_REGISTER)+2                               ; Move W para o byte 2 do registrador W
            movf INT32_PARSE_RESULT+3, 0                                        ; Move o byte 3 do resultado do parse para W
            movwf BANKMASK(COMMANDS_W_REGISTER)+3                               ; Move W para o byte 3 do registrador W
            
            goto commands_print_register_w                                      ; Print do W
        commands_load_command_not_mov_32:                                       ; Label de não ativado
        
        goto commands_print_register_w                                          ; Print do W
    
    commands_echo_command:                                                      ; Comando echo
                                                                                ; Realiza print do texto do comando
                                                                                ; Uso: echo <texto>
                                                                                
        commands_read_whitespace_macro                                          ; Lê whitespaces
        
        commands_echo_command_loop:                                             ; Loop do echo
            movf FSR, 0                                                         ; Move o endereço atual para W
            movwf BANKMASK(COMMANDS_TEMP_FSR)                                   ; Move W para o FSR temp
            
            movf INDF, 0                                                        ; Move o caractere atual para W
            movwf BANKMASK(UART_ECHO_BUFFER)                                    ; Move para o echo buffer (uso temporário)
            
            movlw BANKMASK(UART_OUTPUT_BUFFER)                                  ; Move o endereço do buffer de saída para W
            addwf BANKMASK(UART_OUTPUT_LENGTH), 0                               ; Adiciona o comprimento do buffer de saída, resultado em W
            movwf FSR                                                           ; Move W para FSR
            
            movf BANKMASK(UART_ECHO_BUFFER), 0                                  ; Move o echo buffer para W
            movwf INDF                                                          ; Move W para o caractere atual
            
            incf BANKMASK(UART_OUTPUT_LENGTH)                                   ; Incrementa o comprimento do buffer de saída
            clrf BANKMASK(UART_ECHO_BUFFER)                                     ; Limpa o echo buffer
            
            movf BANKMASK(COMMANDS_TEMP_FSR), 0                                 ; Move o FSR temporário para W
            movwf FSR                                                           ; Move W para FSR
            incf FSR                                                            ; Incrementa FSR
        movlw BANKMASK(UART_INPUT_BUFFER)                                       ; Move o endereço do buffer de entrada para W
        subwf FSR, 0                                                            ; W = FSR - W
        subwf BANKMASK(UART_INPUT_LENGTH), 0                                    ; W = COMPRIMENTO_SAIDA - W
        btfss STATUS, 2                                                         ; Testa se o resultado é 0
        goto commands_echo_command_loop                                         ; Se não, repita o loop
        
        goto commands_command_finish                                            ; Se sim, termine o comando
        
    commands_crc_command:                                                       ; Comando crc
                                                                                ; Retorna o crc de byte único de uma string
                                                                                ; Uso: crc <texto>
                                                                                
        commands_read_whitespace_macro                                          ; Lê whitespaces
        
        clrf CRC_VALUE                                                          ; Limpa o CRC
        
        commands_crc_command_loop:                                              ; Loop do CRC
            movf INDF, 0                                                        ; Move o caractere para W
            xorwf CRC_VALUE                                                     ; CRC_VALUE = W XOR CRC_VALUE
            call compute_crc                                                    ; Chama a subroutine de cálculo do CRC
                
            incf FSR                                                            ; Incrementa o FSR
        movlw BANKMASK(UART_INPUT_BUFFER)                                       ; Move o endereço do buffer de saída para W
        subwf FSR, 0                                                            ; W = FSR - W
        subwf BANKMASK(UART_INPUT_LENGTH), 0                                    ; W = COMPRIMENTO_SAIDA - W
        btfss STATUS, 2                                                         ; Testa se o resultado é 0
        goto commands_crc_command_loop                                          ; Se não, repita o loop
        
                                                                                ; Insere "CRC: 0x" no buffer de saída
        movlw 'C'
        movwf BANKMASK(UART_OUTPUT_BUFFER)+0
        movlw 'R'
        movwf BANKMASK(UART_OUTPUT_BUFFER)+1
        movlw 'C'
        movwf BANKMASK(UART_OUTPUT_BUFFER)+2
        movlw ':'
        movwf BANKMASK(UART_OUTPUT_BUFFER)+3
        movlw ' '
        movwf BANKMASK(UART_OUTPUT_BUFFER)+4
        movlw '0'
        movwf BANKMASK(UART_OUTPUT_BUFFER)+5
        movlw 'x'
        movwf BANKMASK(UART_OUTPUT_BUFFER)+6
        
        movlw 7                                                                 ; Move 7 para W
        movwf BANKMASK(UART_OUTPUT_LENGTH)                                      ; Move W para o comprimento do buffer de saída
        
        movlw BANKMASK(UART_OUTPUT_BUFFER)+7                                    ; Move o endereço do buffer de saída + 7 para W
        movwf FSR                                                               ; Move W para FSR
        
        movf CRC_VALUE, 0                                                       ; Move o CRC calculado para W
        movwf INT8_STRING_VALUE                                                 ; Move W para ser convertido em string
        call int8_hex                                                           ; Chama a subroutine de conversão em hex
        
        movf INT8_STRING_LENGTH, 0                                              ; Move o comprimento da string para W
        addwf BANKMASK(UART_OUTPUT_LENGTH)                                      ; Adiciona W ao comprimento do buffer de saída
        
        goto commands_command_finish                                            ; Termina o comando
        
    commands_empty_command:                                                     ; Comando vazio, não faz nada
        goto commands_command_finish                                            ; Vai para o fim do comando
    
    commands_select_command:                                                    ; Subroutine de seleção de comandos
        clrf BANKMASK(COMMANDS_RETURN_CODE)                                     ; Limpa o código de retorno do comando
        
        movf CRC_VALUE                                                          ; Compara se o CRC do comando é 0
        btfsc STATUS, 2                                                         ; Testa o resultado
        goto commands_empty_command                                             ; Se sim, vá para o comando vazio
        
        commands_if_command_goto COMMANDS_CRC_CRC, commands_crc_command         ; Comando crc
        commands_if_command_goto COMMANDS_CRC_ECHO, commands_echo_command       ; Comando echo
        
        commands_if_command_goto COMMANDS_CRC_MODE, commands_mode_command       ; Comando mode
        commands_if_command_goto COMMANDS_CRC_LOAD, commands_load_command       ; Comando load
        
        commands_if_command_goto COMMANDS_CRC_TO, commands_to_command           ; Comando to
        commands_if_command_goto COMMANDS_CRC_FROM, commands_from_command       ; Comando from
        
        commands_if_command_goto COMMANDS_CRC_ADD, commands_add_command         ; Comando add
        commands_if_command_goto COMMANDS_CRC_SUB, commands_sub_command         ; Comando sub
        commands_if_command_goto COMMANDS_CRC_MUL, commands_mul_command         ; Comando mul
        commands_if_command_goto COMMANDS_CRC_DIV, commands_div_command         ; Comando div
        commands_if_command_goto COMMANDS_CRC_REM, commands_rem_command         ; Comando rem
        
        movlw COMMANDS_CODE_INVALID_COMMAND                                     ; Move o código de comando inválido para W
        movwf BANKMASK(COMMANDS_RETURN_CODE)                                    ; Move W para o código de retorno
        goto commands_command_finish                                            ; Vai para o fim do comando
        
    commands_read_argument:                                                     ; Subroutine para ler um argumento
        clrf BANKMASK(COMMANDS_ARGUMENT_LENGTH)                                 ; Limpa o comprimento do argumento
        commands_read_argument_loop:                                            ; Loop de leitura do argumento
            incf FSR                                                            ; Incrementa FSR
            incf BANKMASK(COMMANDS_ARGUMENT_LENGTH)                             ; Incrementa o comprimento do argumento
        
            movlw BANKMASK(UART_INPUT_BUFFER)                                   ; Move o endereço do buffer de entrada para W
            subwf FSR, 0                                                        ; W = FSR - W
            subwf BANKMASK(UART_INPUT_LENGTH), 0                                ; W = COMPRIMENTO_DA_ENTRADA - W
            btfsc STATUS, 2                                                     ; Testa se o resultado é 0
            goto commands_read_argument_break_loop                              ; Se sim, quebre o loop
        int8_equ 'F', INDF, 'L', ' '                                            ; Compara se o caractere atual é um espaço
        btfss STATUS, 2                                                         ; Testa o resultado
        goto commands_read_argument_loop                                        ; Se não, continue o loop
        commands_read_argument_break_loop:                                      ; Label para quebrar o loop
        
        movf BANKMASK(COMMANDS_ARGUMENT_LENGTH), 0                              ; Move o comprimento do argumento para W
        subwf FSR                                                               ; FSR = FSR - W
        
        return                                                                  ; Retorna a subroutine
        
    commands_read_whitespace:                                                   ; Subroutine para ler whitespaces de FSR
        commands_read_whitespace_loop:                                          ; Loop de leitura
            movlw BANKMASK(UART_INPUT_BUFFER)                                   ; Move o endereço do buffer de entrada para W
            subwf FSR, 0                                                        ; FSR - W = W
            subwf BANKMASK(UART_INPUT_LENGTH), 0                                ; W = COMPRIMENTO_DA_ENTRADA - W
            btfss STATUS, 2                                                     ; Testa se o resultado é 0 (buffer vazio)
            goto commands_read_whitespace_loop_not_zero                         ; Se não, vá para a label de não zero
            retlw 1                                                             ; Se sim, retorne 1 no W
            commands_read_whitespace_loop_not_zero:                             ; Label de não zero
        int8_equ 'F', INDF, 'L', ' '                                            ; Testa se o caractere atual é espaço
        incfsz FSR                                                              ; Incrementa FSR em 1 (incfsz não modifica STATUS)
        nop                                                                     ; Ignora o skip caso ocorra
        btfsc STATUS, 2                                                         ; Compara o resultado
        goto commands_read_whitespace_loop                                      ; Se sim, repita o loop
        
        decf FSR                                                                ; Se não, decrementa o FSR
            
        retlw 0                                                                 ; Retorna 0 no W
    
    commands_uart_ready:                                                        ; Subroutine de uart pronto
        clrf CRC_VALUE                                                          ; Limpa o valor do CRC
        clrf BANKMASK(COMMANDS_ARGUMENT_LENGTH)                                 ; Limpa o comprimento do argumento
        
        movlw BANKMASK(UART_INPUT_BUFFER)                                       ; Move o endereço do buffer de entrada para W
        movwf FSR                                                               ; Move W para FSR
        
        call commands_read_whitespace                                           ; Chama a subroutine de ler whitespace
        andlw 0xFF                                                              ; Compara o retorno
        btfss STATUS, 2                                                         ; Testa se é 0
        goto commands_select_command                                            ; Se não, vá para a seleção de comandos (comando vazio) 
        call commands_read_argument                                             ; Se sim, leia um argumento
        
        commands_uart_ready_loop:                                               ; Loop de cálculo do CRC do comando
            movf INDF, 0                                                        ; Move o caractere atual para W
            xorwf CRC_VALUE                                                     ; CRC_VALUE = W XOR CRC_VALUE
            call compute_crc                                                    ; Chama a subroutine de cálculo do CRC
            
            incf FSR                                                            ; Incrementa o FSR
        decfsz BANKMASK(COMMANDS_ARGUMENT_LENGTH)                               ; Decrementa o comprimento do argumento, pula se 0
        goto commands_uart_ready_loop                                           ; Repete o loop
        
        goto commands_select_command                                            ; Vai para a seleção de comandos
        
    commands_update:                                                            ; Subroutine de update dos comandos
        BANKSEL UART_STATE                                                      ; Seleciona o banco do estado do uart
        BANKISEL UART_INPUT_BUFFER                                              ; Seleciona o banco de entrada para acesso indireto
        movf BANKMASK(UART_STATE), 0                                            ; Move o estado do uart para W
        sublw UART_STATE_WAITING                                                ; Subtrai W do estado de espera
        btfsc STATUS, 2                                                         ; Testa se o resultado é 0
            goto commands_uart_ready                                            ; Se sim, vá para a label de uart pront
        return                                                                  ; Se não, retorne a subroutine
#endif