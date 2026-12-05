    TITLE "UARTAdv"             ; Título
    PROCESSOR 16F628A           ; Define o MCU (PIC16F628A)
    
    CONFIG "FOSC"="HS"          ; Ativa o cristal externo de 16MHz
    CONFIG "WDTE"="OFF"         ; Desativa o Watchdog Timer
    CONFIG "PWRTE"="OFF"        ; Desativa o Power-up Timer
    CONFIG "MCLRE"="OFF"        ; Desativa o MCLR
    CONFIG "BOREN"="OFF"        ; Desativa o Brown-out Detect
    CONFIG "LVP"="OFF"          ; Desativa o Low-Voltage Programming
    CONFIG "CPD"="OFF"          ; Desativa o Data EE Memory Code Protection
    CONFIG "CP"="OFF"           ; Desativa o Code Protection
    
                                ; Inclui o arquivo padrão de assembly do PIC
    #include <xc.inc>
                                ; Inclui o arquivo do uart
    #include "uart.inc"
                                ; Inclui o arquivo de comandos
    #include "commands.inc"
                                ; PSECT para o reset vector
PSECT resetVector,class=CODE,abs,ovrld
    ORG 0x00
    goto start

PSECT code                      ; Define a seção de código
    start:
        call uart_init          ; Inicia o uart
        call commands_init      ; Inicia os comandos
    
        goto loop               ; Vai para o loop principal
    
    loop:                       ; Loop principal
    
        call commands_update    ; Atualiza os comandos
        call uart_update        ; Atualiza o uart
    
        goto loop               ; Volta para o loop
END start