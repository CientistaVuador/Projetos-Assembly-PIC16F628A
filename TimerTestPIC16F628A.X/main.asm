    TITLE "TimerTest"           ; Título
    PROCESSOR 16F628A           ; Define o MCU (PIC16F628A)
                                
    CONFIG "FOSC"="INTOSCIO"    ; Ativa o oscilador interno de 4 MHz
    CONFIG "WDTE"="OFF"         ; Desativa o Watchdog Timer
    CONFIG "PWRTE"="OFF"        ; Desativa o Power-up Timer
    CONFIG "MCLRE"="OFF"        ; Desativa o MCLR
    CONFIG "BOREN"="OFF"        ; Desativa o Brown-out Detect
    CONFIG "LVP"="OFF"          ; Desativa o Low-Voltage Programming
    CONFIG "CPD"="OFF"          ; Desativa o Data EE Memory Code Protection
    CONFIG "CP"="OFF"           ; Desativa o Code Protection
    
    #include <xc.inc>           ; Inclui o arquivo padrão de assembly do PIC
    
PSECT code                      ; Define a seção de código
    goto start                  ; Pula para o início
    
start:                          ; Início
    BANKSEL TRISB               ; Seleciona o banco do TRISB
    bcf TRISB, 5                ; Define a porta 5 para saída
    
    BANKSEL T1CON               ; Seleciona o banco do T1CON
    bcf T1CON, 5                ; Define o prescale do
    bsf T1CON, 4                ; TIMER1 para 2
    bcf T1CON, 1                ; TIMER1 com oscilador interno
    bcf T1CON, 0                ; Mantém o TIMER1 desligado
    
    goto loop                   ; Vai para o loop principal

loop:                           ; Loop principal
    
    BANKSEL T1CON               ; Seleciona o banco do TIMER1
    bcf T1CON, 0                ; Desliga o TIMER1
    movlw 0x3C                  ; Define o TIMER1 para
    movwf TMR1H                 ; 100ms (prescale 2)
    movlw 0xAF                  ;
    movwf TMR1L                 ;
                                ; Nota: O TIMER1 ativa o interrupt no overflow
                                ; logo deve ser iniciado para a subtração
                                ; do valor desejado: 65535 - valor
                                ; ou seja: 65535 - 50000 = 3CAF (hex)
                                ;
                                ; 0,000001 * prescale * size = time
                                ;
    bcf PIR1, 0                 ; Limpa o interrupt do TIMER1
                   
    btfsc PORTB, 5              ; Testa se B5 está ligado ou desligado
    goto $+3                    ; Se sim, então desligue-o
    bsf PORTB, 5                ; Se não, então ligue-o
    goto $+2                    ;
    bcf PORTB, 5                ;
    
    bsf T1CON, 0                ; Liga o TIMER1
    btfss PIR1, 0               ; Testa se o TIMER1 chegou em um overflow
    goto $-1                    ; Se não, repete o teste
    
    goto loop                   ; Volta para o loop


