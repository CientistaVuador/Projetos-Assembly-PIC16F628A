#ifndef UART_INC
#define UART_INC
#include <xc.inc>
#include "int8.inc"
PSECT udata_bank2                                                                           ; Banco 2
    
                                                                                            ; Valores comuns de baud rate
                                                                                            ;
                                                                                            ; 4MHz: 
                                                                                            ;  1200 Baud, SPBRG=51, HIGH_SPEED=0
                                                                                            ;  9600 Baud, SPBRG=25, HIGH_SPEED=1
                                                                                            ; 16MHz:
                                                                                            ;  1200 Baud, SPBRG=207, HIGH_SPEED=0
                                                                                            ;  9600 Baud, SPBRG=25, HIGH_SPEED=0
                                    
                                                                                            ; Baud = Fosc / (M * (SPBRG + 1))
                                                                                            ; M = 16 se HIGH_SPEED = 1
                                                                                            ; M = 64 se HIGH_SPEED = 0
                                                            
    UART_SPBRG EQU 207                                                                      ; Define o SPBRG
    UART_HIGH_SPEED EQU 0                                                                   ; Define o modo de alta velocidade
    
    UART_INPUT_BUFFER_SIZE EQU 16                                                           ; Tamanho do buffer de entrada
    UART_OUTPUT_BUFFER_SIZE EQU 16                                                          ; Tamanho do buffer de saída
    
    UART_STATE: DS 1                                                                        ; Define o estado do UART
    
    UART_STATE_RECEIVING EQU -3                                                             ; Estado de recepção
    UART_STATE_WAITING EQU -2                                                               ; Estado de espera 
                                                                                            ; (CR recebido, aguardando saída, o estado deve ser manualmente
                                                                                            ; movido para UART_STATE_SEND_LF0 para que a transmissão se inicie)
                                                            
    UART_STATE_SEND_LF0 EQU -1                                                              ; Envia um LF (Line feed)
    UART_STATE_SEND_CHAR EQU 0                                                              ; Envia caracteres (de 0 até UART_OUTPUT_BUFFER_SIZE)
    UART_STATE_SEND_CR EQU 0+UART_OUTPUT_BUFFER_SIZE                                        ; Envia um CR (Carriage return)
    UART_STATE_SEND_LF1 EQU 1+UART_OUTPUT_BUFFER_SIZE                                       ; Envia um LF (Line feed)
    UART_STATE_SEND_DSIGN EQU 2+UART_OUTPUT_BUFFER_SIZE                                     ; Envia um dollar sign ($)
    UART_STATE_SEND_SPACE EQU 3+UART_OUTPUT_BUFFER_SIZE                                     ; Envia um espaço
    
                                                                                            ; Buffers
                                                            
    UART_ECHO_BUFFER: DS 1                                                                  ; Buffer de echo (1 byte) (para reenviar o byte recebido) (0x00 indica vazio)
    
    UART_INPUT_BUFFER: DS UART_INPUT_BUFFER_SIZE                                            ; Buffer de recepção (16 bytes)
    UART_INPUT_LENGTH: DS 1                                                                 ; Tamanho para o buffer de recepção (quantidade de caracteres recebidos)
    
    UART_OUTPUT_BUFFER: DS UART_OUTPUT_BUFFER_SIZE                                          ; Buffer de envio (16 bytes)
    UART_OUTPUT_LENGTH: DS 1                                                                ; Tamanho para o buffer de envio (deve ser definido para o tamanho a ser enviado)
    
PSECT code
    uart_init:                                                                              ; Subroutine para inicialização do UART
        BANKSEL UART_INPUT_BUFFER                                                           ; Seleciona o banco de recepção
        
        uart_init_welcome_char MACRO uartChar, uartIndex                                    ; Macro para enviar os caracteres da mensagem de boas vindas
            movlw uartChar                                                                  ; Move o caractere para W
            movwf BANKMASK(UART_OUTPUT_BUFFER)+uartIndex                                    ; Move W para o buffer de saída + índice do caractere
        ENDM                                                                                ; Fim da macro
        
                                                                                            ; Mensagem de boas vindas
        uart_init_welcome_char 'U', 0                                                       ; U
        uart_init_welcome_char 'A', 1                                                       ; A
        uart_init_welcome_char 'R', 2                                                       ; R
        uart_init_welcome_char 'T', 3                                                       ; T
        uart_init_welcome_char ' ', 4                                                       ; 
        uart_init_welcome_char '1', 5                                                       ; 1
        uart_init_welcome_char '2', 6                                                       ; 2
        uart_init_welcome_char '0', 7                                                       ; 0
        uart_init_welcome_char '0', 8                                                       ; 0
        uart_init_welcome_char ' ', 9                                                       ; 
        uart_init_welcome_char 'B', 10                                                      ; B
        uart_init_welcome_char 'a', 11                                                      ; a
        uart_init_welcome_char 'u', 12                                                      ; u
        uart_init_welcome_char 'd', 13                                                      ; d
        
        movlw 14                                                                            ; Move 14 (quantidade de caracteres) para W
        movwf BANKMASK(UART_OUTPUT_LENGTH)                                                  ; Move W para o tamanho do envio
        
        movlw UART_STATE_SEND_CHAR                                                          ; Move o estado de enviando caracteres para W
        movwf BANKMASK(UART_STATE)                                                          ; Move W para o estado atual
        
        clrf BANKMASK(UART_ECHO_BUFFER)                                                     ; Limpa o buffer de echo
        clrf BANKMASK(UART_INPUT_LENGTH)                                                    ; Limpa o tamanho do buffer de recepção
        
        BANKSEL TRISB                                                                       ; Seleciona o banco do TRISB, TXSTA e SPBRG
        bsf TRISB, 2                                                                        ; Ativa o pino 2 (TX)
        bsf TRISB, 1                                                                        ; Ativa o pino 1 (RX)
        
                                                                                            ; Configuração de transmissão
        bcf TXSTA, 6                                                                        ; Ativa transmissão de 8 bits
        bsf TXSTA, 5                                                                        ; Ativa transmissão
        bcf TXSTA, 4                                                                        ; Ativa transmissão assíncrona
        
        IF UART_HIGH_SPEED = 1                                                              ; Se a alta velocidade foi ativada
            bsf TXSTA, 2                                                                    ; Ativa transmissão de alta velocidade
        ELSE                                                                                ; Se não
            bcf TXSTA, 2                                                                    ; Ativa transmissão de baixa velocidade
        ENDIF                                                                               ; Fim da condição
        
        movlw UART_SPBRG                                                                    ; Define a velocidade
        movwf SPBRG                                                                         ; 
    
                                                                                            ; Configuração de recepção
        BANKSEL RCSTA                                                                       ; Seleciona o banco do RCSTA
        bsf RCSTA, 7                                                                        ; Ativa a porta serial
        bcf RCSTA, 6                                                                        ; Seleciona recepção de 8 bits
        bsf RCSTA, 4                                                                        ; Ativa recepção contínua
        return                                                                              ; Retorna a subroutine
    
    uart_update_receive:                                                                    ; Subroutine para recepção (não deve ser chamada diretamente)
        BANKSEL RCSTA                                                                       ; Seleciona o banco do PIR1/RCSTA
        btfss RCSTA, 1                                                                      ; Testa se o OERR foi ativado
        goto uart_update_receive_no_oerr                                                    ; Se não, pula para a label sem oerr
            bcf RCSTA, 4                                                                    ; Se sim, reseta o bit CREN, CREN -> 0
            bsf RCSTA, 4                                                                    ; CREN -> 1
        uart_update_receive_no_oerr:                                                        ; Label sem oerr
        
        BANKSEL UART_ECHO_BUFFER                                                            ; Seleciona o banco do echo buffer
        movf BANKMASK(UART_ECHO_BUFFER)                                                     ; Testa se
        btfsc STATUS, 2                                                                     ; o echo buffer é 0
        goto uart_update_receive_echo_buffer_empty                                          ; Se sim, pule para a label de echo buffer vazio
            movf BANKMASK(UART_ECHO_BUFFER), 0                                              ; Se não, mova o echo buffer para W
            
            BANKSEL PIR1                                                                    ; Selecione o banco do PIR1
            btfss PIR1, 4                                                                   ; Teste se o buffer de transmissão está vazio
            return                                                                          ; Se não, retorne a subroutine
            
            movwf TXREG                                                                     ; Se sim, mova o W para o envio
            
            BANKSEL UART_ECHO_BUFFER                                                        ; Seleciona o banco do echo buffer
            clrf BANKMASK(UART_ECHO_BUFFER)                                                 ; Limpa o echo buffer
        uart_update_receive_echo_buffer_empty:                                              ; Label para o echo buffer vazio
        
        BANKSEL PIR1                                                                        ; Seleciona o banco do PIR1
        btfss PIR1, 5                                                                       ; Testa se um byte foi recebido
        goto uart_update_receive_no_data                                                    ; Se não, pule para a label de sem recepção
            movf RCREG, 0                                                                   ; Se sim, mova o byte recebido para W
            BANKSEL UART_ECHO_BUFFER                                                        ; Seleciona o banco do echo buffer
            movwf BANKMASK(UART_ECHO_BUFFER)                                                ; Move W para o echo buffer
            
            int8_equ 'F', BANKMASK(UART_STATE), 'L', UART_STATE_RECEIVING                   ; Compara se o estado atual é de recepção
            btfsc STATUS, 2                                                                 ; Testa o resultado da comparação
            goto uart_update_receive_state_ok                                               ; Se sim, o estado atual está correto
                clrf BANKMASK(UART_ECHO_BUFFER)                                             ; Se não, limpe o echo buffer (ignora o caractere recebido)
                goto uart_update_receive                                                    ; Retorna para a recepção
            uart_update_receive_state_ok:                                                   ; Label para o estado atual está correto
            
            movf BANKMASK(UART_ECHO_BUFFER)                                                 ; Testa se
            btfsc STATUS, 2                                                                 ; o echo buffer é 0 (NUL) (caractere null recebido)
            goto uart_update_receive                                                        ; Se um null foi recebido, ignore e volte para a recepção
            
            int8_equ 'F', BANKMASK(UART_ECHO_BUFFER), 'L', 0x1B                             ; Compara se o echo buffer é igual ao caractere ESC (Escape)
            btfss STATUS, 2                                                                 ; Testa o resultado da comparação
            goto uart_update_receive_no_escape                                              ; Se não, continue
                clrf BANKMASK(UART_ECHO_BUFFER)                                             ; Se sim, limpe o echo buffer
                goto uart_update_receive                                                    ; Ignore o caractere e volte para a recepção
            uart_update_receive_no_escape:                                                  ; Label para continuar
            
            int8_equ 'F', BANKMASK(UART_ECHO_BUFFER), 'L', 0x08                             ; Compara se o echo buffer é igual ao caractere BS (Backspace)
            btfsc STATUS, 2                                                                 ; Testa se o resultado é 0
            goto uart_update_receive_backspace                                              ; Se sim, processe o backspace
            
            int8_equ 'F', BANKMASK(UART_ECHO_BUFFER), 'L', 0x7F                             ; Compara se o echo buffer é igual ao caractere DEL (Delete)
            btfsc STATUS, 2                                                                 ; Testa se o resultado é 0
            goto uart_update_receive_backspace                                              ; Se sim, processe o del (assumido como sendo o mesmo que backspace)
            
            goto uart_update_receive_skip_backspace                                         ; Pula o processamento de backspace 
                                                                                            ; (caso as duas condições acima não forem atendidas)
                                                            
            uart_update_receive_backspace:                                                  ; Processamento de backspace
                movf BANKMASK(UART_INPUT_LENGTH)                                            ; Testa se
                btfss STATUS, 2                                                             ; o índice de recepção é 0
                goto uart_update_receive_bs_ok                                              ; Se não, vá para a label de OK
                goto uart_update_receive_bs_error                                           ; Se sim, vá para a label de erro
                
                uart_update_receive_bs_ok:                                                  ; Label de OK
                    decf BANKMASK(UART_INPUT_LENGTH)                                        ; Decrementa o índice de recepção em 1 (apaga um caractere)
                    movlw 0x7F                                                              ; Move 0x7F (DEL) para W
                    movwf BANKMASK(UART_ECHO_BUFFER)                                        ; Move W para o echo buffer
                    goto uart_update_receive                                                ; Volta para a recepção
                    
                uart_update_receive_bs_error:                                               ; Label de erro
                    movlw 0x07                                                              ; Move um bell para W para indicar erro
                    movwf BANKMASK(UART_ECHO_BUFFER)                                        ; Move o W para o echo buffer
                    goto uart_update_receive                                                ; Volta para a recepção
            uart_update_receive_skip_backspace:                                             ; Label para pular o processamento de backspace
            
            int8_equ 'F', BANKMASK(UART_ECHO_BUFFER), 'L', 0x0D                             ; Compara se o echo buffer é igual ao caractere CR (Carriage return)
            btfss STATUS, 2                                                                 ; Testa se o resultado é 0
            goto uart_update_receive_cr_not_found                                           ; Se não, pule a mudança de estado
                movlw UART_STATE_WAITING                                                    ; Move o estado de espera para W
                movwf BANKMASK(UART_STATE)                                                  ; Move W para o estado do UART
                goto uart_update_receive                                                    ; Volta para a recepção
            uart_update_receive_cr_not_found:                                               ; Label para pular a mudança de estado
            
            int8_ugeq 'F', BANKMASK(UART_INPUT_LENGTH), 'L', UART_INPUT_BUFFER_SIZE         ; Testa se o índice atual é maior ou igual ao tamanho do buffer de recepção
            btfss STATUS, 0                                                                 ; Testa o resultado (buffer de recepção cheio)
            goto uart_update_receive_buffer_not_full                                        ; Se não, pule para a label de buffer não cheio
                movlw 0x07                                                                  ; Se sim, move um bell para W para indicar erro
                movwf BANKMASK(UART_ECHO_BUFFER)                                            ; Move o W para o echo buffer
                goto uart_update_receive                                                    ; Volta para a recepção
            uart_update_receive_buffer_not_full:                                            ; Label de buffer não cheio
            
            BANKISEL UART_INPUT_BUFFER                                                      ; Seleciona o buffer de recepção para acesso indireto
            movlw BANKMASK(UART_INPUT_BUFFER)                                               ; Move o endereço do buffer para W
            addwf BANKMASK(UART_INPUT_LENGTH), 0                                            ; Adiciona o índice de recepção no W (resultado no W)
            movwf FSR                                                                       ; Move W para o FSR (define o endereço indireto)
            
            movf BANKMASK(UART_ECHO_BUFFER), 0                                              ; Move o echo buffer para W
            movwf INDF                                                                      ; Move W para o endereço indireto atual
            
            incf BANKMASK(UART_INPUT_LENGTH)                                                ; Incrementa o índice de recepção em 1
            goto uart_update_receive                                                        ; Volta para a recepção
        uart_update_receive_no_data:                                                        ; Label de sem recepção de dados detectada
        goto uart_update_send                                                               ; Vai para a subroutine de envio
        
    uart_update_send:                                                                       ; Subroutine para envio (não deve ser chamada diretamente)
        BANKSEL PIR1                                                                        ; Seleciona o banco do PIR1
        btfss PIR1, 4                                                                       ; Testa se o buffer de transmissão está vazio
        return                                                                              ; Se não, retorna a subroutine
        
        BANKSEL UART_STATE                                                                  ; Seleciona o banco do estado do UART

        int8_sgeq 'F', BANKMASK(UART_STATE), 'L', UART_STATE_SEND_LF0                       ; Compara se o estado atual é maior ou igual ao SEND_LF0 (comparação signed)
        btfss STATUS, 2                                                                     ; Testa o resultado
        return                                                                              ; Se não, retorne a subroutine
        
        int8_equ 'F', BANKMASK(UART_STATE), 'L', UART_STATE_SEND_LF0                        ; Compara se o estado atual é LF0
        btfsc STATUS, 2                                                                     ; Testa o resultado
        goto uart_update_send_lf                                                            ; Se sim, vá para o envio de line feed
        
        int8_equ 'F', BANKMASK(UART_STATE), 'L', UART_STATE_SEND_LF1                        ; Compara se o estado atual é LF1
        btfsc STATUS, 2                                                                     ; Testa o resultado
        goto uart_update_send_lf                                                            ; Se sim, vá para o envio de line feed
        
        goto uart_update_send_skip_lf                                                       ; Pula o envio de line feed (caso as comparações acima falhem)
        uart_update_send_lf:                                                                ; Label para envio de line feed
            incf BANKMASK(UART_STATE)                                                       ; Incrementa o estado atual
            
            BANKSEL TXREG                                                                   ; Seleciona o banco do TXREG
            movlw 0x0A                                                                      ; Move 0x0A (LF) para W
            movwf TXREG                                                                     ; Move W para TXREG
            return                                                                          ; Retorna a subroutine
        uart_update_send_skip_lf:                                                           ; Label para pular o envio de line feed
        
        int8_equ 'F', BANKMASK(UART_STATE), 'L', UART_STATE_SEND_CR                         ; Compara se o estado atual é CR
        btfss STATUS, 2                                                                     ; Testa o resultado
        goto uart_update_send_skip_cr                                                       ; Se não, pula o envio de CR
            incf BANKMASK(UART_STATE)                                                       ; Incrementa o estado atual
            
            BANKSEL TXREG                                                                   ; Seleciona o banco do TXREG
            movlw 0x0D                                                                      ; Move 0x0D (CR) para W
            movwf TXREG                                                                     ; Move W para TXREG
            return                                                                          ; Retorna a subroutine
        uart_update_send_skip_cr:                                                           ; Label para pular o envio de CR
        
        int8_equ 'F', BANKMASK(UART_STATE), 'L', UART_STATE_SEND_DSIGN                      ; Compara se o estado atual é DSIGN ($)
        btfss STATUS, 2                                                                     ; Testa o resultado
        goto uart_update_send_skip_dsign                                                    ; Se não, pula o envio de $
            incf BANKMASK(UART_STATE)                                                       ; Incrementa o estado atual
            
            BANKSEL TXREG                                                                   ; Seleciona o banco do TXREG
            movlw 0x24                                                                      ; Move 0x24 ($) para W
            movwf TXREG                                                                     ; Move W para TXREG
            return                                                                          ; Retorna a subroutine
        uart_update_send_skip_dsign:                                                        ; Label para pular o envio de $
    
        int8_equ 'F', BANKMASK(UART_STATE), 'L', UART_STATE_SEND_SPACE                      ; Compara se o estado atual é SEND_SPACE
        btfss STATUS, 2                                                                     ; Testa o resultado
        goto uart_update_send_skip_space                                                    ; Se não, pula o envio de espaço
            movlw UART_STATE_RECEIVING                                                      ; Move o estado de recepção para W
            movwf BANKMASK(UART_STATE)                                                      ; Move W para o estado atual (redefine para recepção)
            
            clrf BANKMASK(UART_INPUT_LENGTH)                                                ; Limpa o índice de recepção
            clrf BANKMASK(UART_OUTPUT_LENGTH)                                               ; Limpa o índice de envio
            
            BANKSEL TXREG                                                                   ; Seleciona o banco do TXREG
            movlw 0x20                                                                      ; Move 0x20 (espaço) para W
            movwf TXREG                                                                     ; Move W para TXREG
            return                                                                          ; Retorna a subroutine
        uart_update_send_skip_space:                                                        ; Label para pular o envio de espaço
        
        int8_ugeq 'F', BANKMASK(UART_STATE), 'F', BANKMASK(UART_OUTPUT_LENGTH)              ; Compara se o estado atual é maior ou igual ao tamanho do buffer de saída
        btfss STATUS, 0                                                                     ; Testa o resultado (fim do envio)
        goto uart_update_send_skip_finish                                                   ; Se não, pula o fim do envio
            movlw UART_STATE_SEND_CR                                                        ; Move o estado de CR para W
            movwf BANKMASK(UART_STATE)                                                      ; Move W para o estado atual (redefine para CR)
            
            goto uart_update_send                                                           ; Repete a subroutine de envio (para enviar o CR)
        uart_update_send_skip_finish:                                                       ; Label para pular o fim do envio
        
        BANKISEL UART_OUTPUT_BUFFER                                                         ; Seleciona o buffer de envio para acesso indireto
        movlw BANKMASK(UART_OUTPUT_BUFFER)                                                  ; Move o endereço do buffer de envio para W
        addwf BANKMASK(UART_STATE), 0                                                       ; Adiciona o estado atual ao W
        movwf FSR                                                                           ; Move W para FSR (endereço de acesso indireto)
        
        incf BANKMASK(UART_STATE)                                                           ; Incrementa o estado atual
        
        movf INDF, 0                                                                        ; Lê o caractere atual para W
        BANKSEL TXREG                                                                       ; Seleciona o banco do TXREG
        movwf TXREG                                                                         ; Move W para TXREG
        
        return                                                                              ; Retorna a subroutine
    
    uart_loopback:                                                                          ; Subroutine para fazer loopback dos dados recebidos (útil para testes)
        BANKSEL UART_STATE                                                                  ; Seleciona o banco do estado do uart
        int8_equ 'F', BANKMASK(UART_STATE), 'L', UART_STATE_WAITING                         ; Compara se o estado atual é de espera
        btfss STATUS, 2                                                                     ; Testa o resultado
        goto uart_loopback_not_waiting                                                      ; Se não, pule para a label de estado não espera
            BANKISEL UART_INPUT_BUFFER                                                      ; Seleciona o banco de recepção/envio para acesso indireto
            clrf BANKMASK(UART_OUTPUT_LENGTH)                                               ; Limpa o índice de envio
            
            uart_loopback_loop:
            IF UART_INPUT_BUFFER_SIZE > UART_OUTPUT_BUFFER_SIZE                             ; Macro IF: Se o buffer de input for maior que o buffer de output
                int8_ugeq 'F', BANKMASK(UART_OUTPUT_LENGTH), 'L', UART_OUTPUT_BUFFER_SIZE   ; Compara se o tamanho atual da saída é maior ou igual ao tamanho do buffer de saída
                btfsc STATUS, 0                                                             ; Testa o resultado
                goto uart_loopback_finished                                                 ; Se sim, quebre o loop
            ENDIF                                                                           ; Fim do IF macro
            int8_ugeq 'F', BANKMASK(UART_OUTPUT_LENGTH), 'F', BANKMASK(UART_INPUT_LENGTH)   ; Compara se o tamanho da saída é maior ou igual ao tamanho da entrada
            btfsc STATUS, 0                                                                 ; Testa o resultado
            goto uart_loopback_finished                                                     ; Se sim, quebre o loop
                
                movlw BANKMASK(UART_INPUT_BUFFER)                                           ; Move o endereço do buffer de recepção para W
                addwf BANKMASK(UART_OUTPUT_LENGTH), 0                                       ; Adiciona o índice de envio no W (resultado no W)
                movwf FSR                                                                   ; Move W para FSR (endereço de acesso indireto)
                
                movf INDF, 0                                                                ; Move o byte do endereço atual para W
                movwf BANKMASK(UART_ECHO_BUFFER)                                            ; Move W para o echo buffer
                
                movlw BANKMASK(UART_OUTPUT_BUFFER)                                          ; Move o endereço do buffer de envio para W
                addwf BANKMASK(UART_OUTPUT_LENGTH), 0                                       ; Adiciona o índice de envio no W (resultado no W)
                movwf FSR                                                                   ; Move W para FSR (endereço de acesso indireto)
                
                movf BANKMASK(UART_ECHO_BUFFER), 0                                          ; Move o echo buffer para W
                movwf INDF                                                                  ; Move W para o endereço atual
                
                incf BANKMASK(UART_OUTPUT_LENGTH)                                           ; Incrementa o índice de envio
                
                goto uart_loopback_loop                                                     ; Realiza o loop novamente
            uart_loopback_finished:                                                         ; Label para quebrar o loop
            
            clrf BANKMASK(UART_ECHO_BUFFER)                                                 ; Limpa o echo buffer
            movlw UART_STATE_SEND_LF0                                                       ; Move o estado de LF0 para W
            movwf BANKMASK(UART_STATE)                                                      ; Move W para o estado atual (inicia a transmissão)
        uart_loopback_not_waiting:                                                          ; Label de estado não espera
        return                                                                              ; Retorne a subroutine
        
    uart_update:                                                                            ; Label para atualizar o UART (deve ser chamada toda vez no loop principal)
        goto uart_update_receive                                                            ; Vai para a subroutine de recepção
        
#endif 