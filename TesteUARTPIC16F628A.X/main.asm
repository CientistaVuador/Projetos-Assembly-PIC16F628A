    TITLE "TesteUART"           ; Título
    PROCESSOR 16F628A           ; Define o MCU (PIC16F628A)
                                ; Inclui o arquivo padrão de assembly do PIC
                                
    CONFIG "FOSC"="INTOSCIO"    ; Ativa o oscilador interno de 4 MHz
    CONFIG "WDTE"="OFF"         ; Desativa o Watchdog Timer
    CONFIG "PWRTE"="OFF"        ; Desativa o Power-up Timer
    CONFIG "MCLRE"="OFF"        ; Desativa o MCLR
    CONFIG "BOREN"="OFF"        ; Desativa o Brown-out Detect
    CONFIG "LVP"="OFF"          ; Desativa o Low-Voltage Programming
    CONFIG "CPD"="OFF"          ; Desativa o Data EE Memory Code Protection
    CONFIG "CP"="OFF"           ; Desativa o Code Protection
    
    #include <xc.inc>  
    
    movfw MACRO arg1            ; Função macro de ajuda movfw
        movf arg1, 0            ; O mesmo que movf F, 0 (move F para o W)
    ENDM                        ;
    
PSECT code                      ; Define a seção de código
    goto start                  ; Pula para o início
    
wait_tx:                        ; Aguarda um byte ser enviado
    BANKSEL PIR1                ; Seleciona o banco do PIR1
    btfss PIR1, 4               ; Testa se o byte foi enviado
    goto wait_tx                ; Se não, teste novamente
    
    return                      ; Retorna a subroutine
    
wait_rx:                        ; Aguarda um byte ser recebido
    BANKSEL PIR1                ; Seleciona o banco do PIR1
    btfss PIR1, 5               ; Testa se um byte foi recebido
    goto wait_rx                ; Se não, teste novamente
    
    return                      ; Retorna a subroutine
    
start:
    BANKSEL TRISB               ; Seleciona o banco do TRISB
    bsf TRISB, 2                ; Ativa o pino 2 (TX)
    bsf TRISB, 1                ; Ativa o pino 1 (RX)
    
                                ; Configuração de transmissão
    BANKSEL TXSTA               ; Seleciona o banco do TXSTA
    bcf TXSTA, 6                ; Ativa transmissão de 8 bits
    bsf TXSTA, 5                ; Ativa transmissão
    bcf TXSTA, 4                ; Ativa transmissão assíncrona
    bsf TXSTA, 2                ; Ativa transmissão de alta velocidade
    
                                ; Configuração de recepção
    BANKSEL RCSTA               ; Seleciona o banco do RCSTA
    bsf RCSTA, 7                ; Ativa a porta serial
    bcf RCSTA, 6                ; Seleciona recepção de 8 bits
    bsf RCSTA, 4                ; Ativa recepção contínua
    
    BANKSEL SPBRG               ; Seleciona o banco da velocidade
    movlw 25                    ; Define a velocidade para
    movwf SPBRG                 ; 9600 baud (~9700 real)
    
    goto loop                   ; Vai para o loop principal

loop:                           ; Loop principal
    
    sendl MACRO arg1            ; Macro para enviar um literal
        call wait_tx            ; Aguarda pelo envio
        BANKSEL TXREG           ; Seleciona o banco do TXREG
        movlw arg1              ; Move a literal arg1 para W
        movwf TXREG             ; Move W para TXREG
    ENDM                        ; Fim da macro
    
    call wait_rx                ; Aguarda um byte ser recebido
    
    sendl 'V'                   ; V
    sendl 'o'                   ; o
    sendl 'c'                   ; c
    sendl 'e'                   ; e
    sendl ' '                   ; 
    sendl 'a'                   ; a
    sendl 'p'                   ; p
    sendl 'e'                   ; e
    sendl 'r'                   ; r
    sendl 't'                   ; t
    sendl 'o'                   ; o
    sendl 'u'                   ; u
    sendl ':'                   ; :
    sendl ' '                   ; 
    
    call wait_tx                ; Espera pelo envio
    BANKSEL RCREG               ; Seleciona o banco do RCREG/TXREG
    movfw RCREG                 ; Move o byte recebido para W
    movwf TXREG                 ; Move o W para o TXREG (envia o byte)
    
    sendl 0x0D                  ; CR
    sendl 0x0A                  ; LF
    
    goto loop                   ; Volta para o loop