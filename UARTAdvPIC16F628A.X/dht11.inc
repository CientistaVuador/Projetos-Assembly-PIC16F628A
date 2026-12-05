#ifndef DHT11_INC
#define DHT11_INC
#include <xc.inc>                
                                            ; DHT11
PSECT udata_bank0                           ; INÍCIO DA CONFIGURAÇÃO E MACROS (Banco de memória 0)
            
                                            ; Dados do sensor
    DHT11_INT_RH_D: DS 1                    ; Umidade (parte inteira)
    DHT11_DEC_RH_D: DS 1                    ; Umidade (parte decimal) (não utilizada no DHT11)
    DHT11_INT_TP_D: DS 1                    ; Temperatura (parte inteira)
    DHT11_DEC_TP_D: DS 1                    ; Temperatura (parte decimal) (utilizada em alguns DHT11)
    DHT11_CHECKSUM: DS 1                    ; Checksum
    
    DHT11_TRIS EQU TRISB                    ; Define o controle da porta do DHT11
    DHT11_PORT EQU PORTB                    ; Define a porta do DHT11
    DHT11_DPIN EQU 5                        ; Define o pino do DHT11
 
    dht11_set_timer1_prescale MACRO         ; Define o prescale
        ;bcf T1CON, 5                       ; Prescale 1 (4 MHz)
        ;bcf T1CON, 4                       ; 
    
        ;bcf T1CON, 5                       ; Prescale 2 (8 MHz)
        ;bsf T1CON, 4                       ;
    
        bsf T1CON, 5                        ; Prescale 4 (16 MHz)
        bcf T1CON, 4                        ;
    ENDM
    
    dht11_push_carry MACRO                  ; Shift register para o DHT11
                                            ; Bits entram pelo carry do registrador STATUS
        BANKSEL DHT11_INT_RH_D              ; Seleciona o banco dos dados do sensor
    
        rlf DHT11_CHECKSUM                  ; DHT11_CHECKSUM <- Carry (Entrada)
        rlf DHT11_DEC_TP_D                  ; DHT11_DEC_TP_D <- Carry (DHT11_CHECKSUM)
        rlf DHT11_INT_TP_D                  ; DHT11_INT_TP_D <- Carry (DHT11_DEC_TP_D)
        rlf DHT11_DEC_RH_D                  ; DHT11_DEC_RH_D <- Carry (DHT11_INT_TP_D)
        rlf DHT11_INT_RH_D                  ; DHT11_INT_RH_D <- Carry (DHT11_DEC_RH_D)
                                            ; ************** <- Carry (DHT11_INT_RH_D, ignorado)
    ENDM

    dht11_set_timer1 MACRO t_high, t_low    ; Define o TIMER1
        BANKSEL T1CON                       ; Seleciona o banco do T1CON, TMR1H, TMR1L e PIR1
        bcf T1CON, 0                        ; Desliga o TIMER1
        dht11_set_timer1_prescale           ; Define o prescale do TIMER1
    
        movlw t_high                        ; Define o tempo do TIMER1
        movwf TMR1H                         ;
        movlw t_low                         ;
        movwf TMR1L                         ;
        bcf PIR1, 0                         ; Limpa o interrupt do TIMER1
    
        bsf T1CON, 0                        ; Liga o TIMER1
    ENDM

PSECT code                                  ; FIM DA CONFIGURAÇÃO E COMEÇO DO CÓDIGO

    dht11_finish:                           ; Subroutine para finalizar os dados
        BANKSEL T1CON                       ; Seleciona o banco do TIMER1
        bcf T1CON, 0                        ; Desliga o TIMER1
    
                                            ; Verificação da checksum
        BANKSEL DHT11_INT_RH_D              ; Seleciona o banco dos dados do sensor
        clrw                                ; Zera W
        addwf DHT11_INT_RH_D, 0             ; Adiciona DHT11_INT_RH_D ao W
        addwf DHT11_DEC_RH_D, 0             ; Adiciona DHT11_DEC_RH_D ao W
        addwf DHT11_INT_TP_D, 0             ; Adiciona DHT11_INT_TP_D ao W
        addwf DHT11_DEC_TP_D, 0             ; Adiciona DHT11_DEC_TP_D ao W
        subwf DHT11_CHECKSUM, 0             ; Subtrai a checksum da checksum calculada
    
        btfsc STATUS, 2                     ; Testa se o resultado é 0
        retlw 0                             ; Se sim, retorna 0 (sucesso)
        retlw 1                             ; Se não, retorna 1 (erro)

    dht11_read_space:                       ; Subroutine para ler as pausas enviadas pelo DHT11
        dht11_set_timer1 0xFF, 0x00         ; Redefine o TIMER1 para 255 ciclos
                                            ; (Evita que o MCU fique esperando para sempre)
    
        dht11_read_space_test:              ; Testa se o pino do DHT11 está em 0
            BANKSEL DHT11_PORT              ; Seleciona o banco da porta
            btfsc DHT11_PORT, DHT11_DPIN    ; Testa se o pino está ligado
            goto dht11_read_bit             ; Se sim, vá para a leitura de bit
            BANKSEL PIR1                    ; Se não, Seleciona o banco do PIR1
            btfsc PIR1, 0                   ; e verifica se o timer atingiu um overflow
            goto dht11_finish               ; Se atingiu um overflow, finalize a recepção de dados
            goto dht11_read_space_test      ; Se não atingiu, teste o pino novamente

    dht11_read_bit:                         ; Subroutine para ler os bits enviados pelo DHT11
        dht11_set_timer1 0xFF, 0x00         ; Redefine o TIMER1 para 255 ciclos
                                            ; (Evita que o MCU fique esperando para sempre
                                            ; e nos permite calcular o bit)
    
        dht11_read_bit_test:                ; Testa se o pino do DHT11 está em 1
            BANKSEL DHT11_PORT              ; Seleciona o banco da porta
            btfsc DHT11_PORT, DHT11_DPIN    ; Testa se o pino está ligado
            goto dht11_read_bit_try_again   ; Se sim, teste novamente
            goto dht11_read_bit_output      ; Se não, calcule o bit e envie para o shift register
    
            dht11_read_bit_try_again:       ; Testa o bit novamente (ou timeout)
                BANKSEL PIR1                ; Seleciona o banco do PIR1
                btfsc PIR1, 0               ; Testa se o TIMER1 entrou em um overflow
                goto dht11_finish           ; Se sim, finalize a recepção de dados
                goto dht11_read_bit_test    ; Se não, teste novamente
    
            dht11_read_bit_output:          ; Bit chegou em 0, envie o resultado para a saída
                BANKSEL T1CON               ; Seleciona o banco do T1CON, TMR1L e STATUS
                bcf T1CON, 0                ; Desliga o TIMER1
                movf TMR1L, 0               ; Move TMR1L para W (Tempo contado -> W)
                sublw 50                    ; Subtrai 50 de W (50 - W)
                                            ; Carry de STATUS agora contém o bit invertido
                movf STATUS, 0              ; Move STATUS para W
                xorlw 0x01                  ; XOR de 0x01 com W (Inverte o carry)
                movwf STATUS                ; Move W para STATUS (Com o carry invertido)
                dht11_push_carry            ; Envia o carry para o shift register
                goto dht11_read_space       ; Lê a pausa enviada pelo DHT11
    
    dht11:                                  ; Subroutine principal, somente essa deve ser chamada
        BANKSEL DHT11_INT_RH_D              ; Seleciona o banco dos dados do sensor
        clrf DHT11_INT_RH_D                 ; 
        clrf DHT11_DEC_RH_D                 ; Zera todos os dados
        clrf DHT11_INT_TP_D                 ;
        clrf DHT11_DEC_TP_D                 ;
        movlw 0xFF                          ; Exceto a checksum que é preenchida com
        movwf DHT11_CHECKSUM                ; 0xFF
    
        BANKSEL DHT11_TRIS                  ; Seleciona o banco do controle da porta
        bcf DHT11_TRIS, DHT11_DPIN          ; Define o pino para saída
        
        BANKSEL DHT11_PORT                  ; Seleciona o banco da porta
        bcf DHT11_PORT, DHT11_DPIN          ; Puxa o pino para LOW
    
        dht11_set_timer1 0x9E, 0x57         ; Define o TIMER1 para o tempo de início (25ms)
        btfss PIR1, 0                       ; Testa se o TIMER1 chegou em um overflow
        goto $-1                            ; Se não, repete o teste
    
        BANKSEL DHT11_TRIS                  ; Seleciona o banco do controle da porta
        bsf DHT11_TRIS, DHT11_DPIN          ; Define o pino para entrada
    
        goto dht11_read_bit                 ; Começa a ler os bits
#endif