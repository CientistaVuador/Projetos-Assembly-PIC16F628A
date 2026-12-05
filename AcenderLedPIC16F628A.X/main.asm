    TITLE "AcenderLed"
    PROCESSOR 16F628A
    #include <xc.inc>
    
    CONFIG "FOSC"="INTOSCIO"
    CONFIG "WDTE"="OFF"
    CONFIG "PWRTE"="OFF"
    CONFIG "MCLRE"="OFF"
    CONFIG "BOREN"="OFF"
    CONFIG "LVP"="OFF"
    CONFIG "CPD"="OFF"
    CONFIG "CP"="OFF"
    
    TURN_ON_LED EQU 1
    
PSECT code
    goto start

start:
    BANKSEL(TRISB)
    bcf BANKMASK(TRISB), 0
    
    BANKSEL(PORTB)
    IF TURN_ON_LED
	bsf BANKMASK(PORTB), 0
    ELSE
	bcf BANKMASK(PORTB), 0
    ENDIF
    
loop:
    goto loop