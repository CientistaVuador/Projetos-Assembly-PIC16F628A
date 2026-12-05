    TITLE "PiscarLed"           ; Título
    PROCESSOR 16F628A           ; Define o MCU (PIC16F628A)
    #include <xc.inc>           ; Inclui o arquivo padrão de assembly do PIC
    
    CONFIG "FOSC"="INTOSCIO"    ; Ativa o oscilador interno de 4 MHz
    CONFIG "WDTE"="OFF"         ; Desativa o Watchdog Timer
    CONFIG "PWRTE"="OFF"        ; Desativa o Power-up Timer
    CONFIG "MCLRE"="OFF"        ; Desativa o MCLR
    CONFIG "BOREN"="OFF"        ; Desativa o Brown-out Detect
    CONFIG "LVP"="OFF"          ; Desativa o Low-Voltage Programming
    CONFIG "CPD"="OFF"          ; Desativa o Data EE Memory Code Protection
    CONFIG "CP"="OFF"           ; Desativa o Code Protection
    
    movfw MACRO arg1            ; Função macro de ajuda movfw
        movf arg1, 0            ; O mesmo que movf F, 0 (move F para o W)
    ENDM                        ;
    
    BANK1 EQU 00h               ; Endereço inicial do banco 1
    BANK2 EQU 80h               ; Endereço inicial do banco 2
    BANK3 EQU 100h              ; Endereço inicial do banco 3
    BANK4 EQU 180h              ; Endereço inicial do banco 4
    
    DELAY_VALUE_0 EQU 20h       ; Repetições do loop 0 do delay
    DELAY_VALUE_1 EQU 21h       ; Repetições do loop 1 do delay
    DELAY_VALUE_2 EQU 22h       ; Repetições do loop 2 do delay
    DELAY_REG_0 EQU 23h         ; Uso interno do delay
    DELAY_REG_1 EQU 24h         ; Uso interno do delay
    DELAY_REG_2 EQU 25h         ; Uso interno do delay
    
PSECT code                      ; Define a seção de código
    goto start                  ; Pula para o início
    
                                ; Matemática do delay:
                                ; (assumindo 3 loops)
    
                                ; cálculo de tempo individual por loop
                                ; l = c * r * t
                                ; l -> tempo individual do loop
                                ; c -> ciclos do loop (sem contar o loop interno)
                                ; r -> repetições do loop
                                ; t -> tempo por ciclo
    
                                ; cálculo de tempo total
                                ; f = (((l0 * r1) + l1) * r2) + l2
                                ; f -> tempo total dos loops
                                ; l0 -> tempo individual do loop 0
                                ; r1 -> repetições do loop 1
                                ; l1 -> tempo individual do loop 1
                                ; r2 -> repetições do loop 2
                                ; l2 -> tempo individual do loop 2
    
                                ; tempo por ciclo: 0,000001s -> t = 1 / (4000000 / 4)
                                ; para repetições 25, 100, 100 (de dentro para fora)
                                ; l0 = 4 * 25 * 0,000001 = 0,0001s
                                ; l1 = 5 * 100 * 0,000001 = 0,0005s
                                ; l2 = 5 * 100 * 0,000001 = 0,0005s
    
                                ; f = (((0,0001 * 100) + 0,0005) * 100) + 0,0005 = 1,0505s
    
delay:                          ; Delay
    BANKSEL BANK1               ; Seleciona o banco 1
    
    movfw DELAY_VALUE_2         ; Define o REG_2 para as repetições
    movwf DELAY_REG_2           ;
    
    movfw DELAY_VALUE_1         ; Define o REG_1 para as repetições
    movwf DELAY_REG_1           ;
    
    movfw DELAY_VALUE_0         ; Define o REG_0 para as repetições
    movwf DELAY_REG_0           ;
    
    nop                         ; Loop 0 com 4 ciclos
    decfsz DELAY_REG_0          ; Loop 0
    goto $-2                    ;
    
    decfsz DELAY_REG_1          ; Loop 1
    goto $-6                    ;
    
    decfsz DELAY_REG_2          ; Loop 2
    goto $-10                   ;
    
    return                      ; Retorna a coroutine
    
start:                          ; Início
    BANKSEL BANK2               ; Seleciona o banco 2
    bcf TRISB, 0                ; Ativa o pino 0 do PORTB
    
    BANKSEL BANK1               ; Seleciona o banco 1
    clrf INTCON                 ; Desativa interrupções (incluindo a do pino 0)
    
    movlw 250                   ; 250 Repetições no loop 0
    movwf DELAY_VALUE_0         ;
    movlw 20                    ; 20 Repetições no loop 1
    movwf DELAY_VALUE_1         ;
    movlw 250                   ; 250 Repetições no loop 2
    movwf DELAY_VALUE_2         ; 
                                ; Total: ~5 segundos de delay
    goto loop                   ; Vai para o loop principal
    
loop:                           ; Loop principal
    bcf PORTB, 0                ; Pino 0 no PORTB para low
    call delay                  ; Delay de ~5 segundos
    
    bsf PORTB, 0                ; Pino 0 no PORTB para high
    call delay                  ; Delay de ~5 segundos
    
    goto loop                   ; Volta para o loop