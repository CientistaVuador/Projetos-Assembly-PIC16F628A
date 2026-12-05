#ifndef COMMANDS_INC
#define COMMANDS_INC
#include <xc.inc>
#include "uart.inc"
#include "crc.inc"
#include "int8.inc"
#include "dht11.inc"
PSECT udata_bank0
    COMMANDS_COMMAND_ARGUMENT_INDEX: DS 1
    COMMANDS_COMMAND_RETURN_CODE: DS 1
    
    COMMANDS_CODE_INVALID_COMMAND EQU -1
    COMMANDS_CODE_OK EQU 0
    COMMANDS_CODE_NOT_IMPLEMENTED EQU 1
    
    COMMANDS_CRC_EMPTY EQU 0x00
    COMMANDS_CRC_CRC EQU 0xED
    COMMANDS_CRC_ECHO EQU 0xA4
    COMMANDS_CRC_TEMP EQU 0xD7
    COMMANDS_CRC_TEMP_INT: DS 1
    COMMANDS_CRC_TEMP_DEC: DS 1
    COMMANDS_CRC_RH EQU 0x2F
    COMMANDS_CRC_RH_INT: DS 1
 
PSECT code
    commands_command_finish:
        BANKSEL COMMANDS_COMMAND_RETURN_CODE
        movf COMMANDS_COMMAND_RETURN_CODE
        btfsc STATUS, 2
        goto commands_command_finish_no_error
            movf COMMANDS_COMMAND_RETURN_CODE, 0
            sublw COMMANDS_CODE_INVALID_COMMAND
            btfss STATUS, 2
            goto commands_command_finish_generic_error
            goto commands_command_finish_invalid_command
            commands_command_finish_generic_error:
                BANKSEL UART_OUTPUT_BUFFER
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
                
                movlw 6 + 3
                movwf BANKMASK(UART_OUTPUT_LENGTH)
                
                BANKSEL COMMANDS_COMMAND_RETURN_CODE
                movf COMMANDS_COMMAND_RETURN_CODE, 0
                movwf INT8_STRING_VALUE
                call int8_ustring
                
                BANKSEL UART_OUTPUT_BUFFER
                
                movf INT8_STRING+1, 0
                movwf BANKMASK(UART_OUTPUT_BUFFER)+6
                
                movf INT8_STRING+2, 0
                movwf BANKMASK(UART_OUTPUT_BUFFER)+7
                
                movf INT8_STRING+3, 0
                movwf BANKMASK(UART_OUTPUT_BUFFER)+8
                                
                goto commands_command_finish_no_error
            commands_command_finish_invalid_command:
                BANKSEL UART_OUTPUT_BUFFER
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
                
                movlw 6
                movwf BANKMASK(UART_OUTPUT_LENGTH)
                
                goto commands_command_finish_no_error
        commands_command_finish_no_error:
        BANKSEL UART_STATE
        movlw UART_STATE_SEND_LF0
        movwf BANKMASK(UART_STATE)
        return
    
        
    commands_rh_command:
        BANKSEL UART_OUTPUT_BUFFER
        movlw 'R'
        movwf BANKMASK(UART_OUTPUT_BUFFER)+0
        movlw 'H'
        movwf BANKMASK(UART_OUTPUT_BUFFER)+1 
        movlw ':'
        movwf BANKMASK(UART_OUTPUT_BUFFER)+2
        movlw ' '
        movwf BANKMASK(UART_OUTPUT_BUFFER)+3
        
        call dht11
        andlw 0x01
        btfss STATUS, 2
        goto commands_rh_command_skip_update_rh
            movf DHT11_INT_RH_D, 0
            movwf COMMANDS_CRC_RH_INT
        commands_rh_command_skip_update_rh:
        
        movf COMMANDS_CRC_RH_INT, 0
        movwf INT8_STRING_VALUE
        call int8_ustring
        
        BANKSEL UART_OUTPUT_BUFFER
        movf INT8_STRING+2, 0
        movwf BANKMASK(UART_OUTPUT_BUFFER)+4
        movf INT8_STRING+3, 0
        movwf BANKMASK(UART_OUTPUT_BUFFER)+5
        movlw '.'
        movwf BANKMASK(UART_OUTPUT_BUFFER)+6
        movlw '0'
        movwf BANKMASK(UART_OUTPUT_BUFFER)+7
        movlw '%'
        movwf BANKMASK(UART_OUTPUT_BUFFER)+8
        
        movlw 9
        movwf BANKMASK(UART_OUTPUT_LENGTH)
        
        goto commands_command_finish
        
    commands_temp_command:
        BANKSEL UART_OUTPUT_BUFFER
        movlw 'T'
        movwf BANKMASK(UART_OUTPUT_BUFFER)+0
        movlw 'e'
        movwf BANKMASK(UART_OUTPUT_BUFFER)+1 
        movlw 'm'
        movwf BANKMASK(UART_OUTPUT_BUFFER)+2
        movlw 'p'
        movwf BANKMASK(UART_OUTPUT_BUFFER)+3
        movlw ':'
        movwf BANKMASK(UART_OUTPUT_BUFFER)+4
        movlw ' '
        movwf BANKMASK(UART_OUTPUT_BUFFER)+5
        
        call dht11
        andlw 0x01
        btfss STATUS, 2
        goto commands_temp_command_skip_update_temp
            movf DHT11_INT_TP_D, 0
            movwf COMMANDS_CRC_TEMP_INT
            movf DHT11_DEC_TP_D, 0
            movwf COMMANDS_CRC_TEMP_DEC
        commands_temp_command_skip_update_temp:
        
        movf COMMANDS_CRC_TEMP_INT, 0
        movwf INT8_STRING_VALUE
        call int8_sstring
        
        BANKSEL UART_OUTPUT_BUFFER
        movf INT8_STRING+0, 0
        movwf BANKMASK(UART_OUTPUT_BUFFER)+6
        movf INT8_STRING+1, 0
        movwf BANKMASK(UART_OUTPUT_BUFFER)+7
        movf INT8_STRING+2, 0
        movwf BANKMASK(UART_OUTPUT_BUFFER)+8
        movf INT8_STRING+3, 0
        movwf BANKMASK(UART_OUTPUT_BUFFER)+9
        
        movlw '.'
        movwf BANKMASK(UART_OUTPUT_BUFFER)+10
        
        BANKSEL COMMANDS_CRC_TEMP_DEC
        movf COMMANDS_CRC_TEMP_DEC, 0
        movwf INT8_STRING_VALUE
        call int8_ustring
        
        BANKSEL UART_OUTPUT_BUFFER
        movf INT8_STRING+3, 0
        movwf BANKMASK(UART_OUTPUT_BUFFER)+11
        
        movlw 0xB0
        movwf BANKMASK(UART_OUTPUT_BUFFER)+12
        
        movlw 'C'
        movwf BANKMASK(UART_OUTPUT_BUFFER)+13
        
        movlw 14
        movwf BANKMASK(UART_OUTPUT_LENGTH)
        
        goto commands_command_finish
        
    commands_echo_command:
        commands_echo_command_loop:
        BANKSEL COMMANDS_COMMAND_ARGUMENT_INDEX
        movf COMMANDS_COMMAND_ARGUMENT_INDEX, 0
        BANKSEL UART_INPUT_LENGTH
        subwf BANKMASK(UART_INPUT_LENGTH), 0
        btfsc STATUS, 2
        goto commands_echo_command_loop_break
            
            movlw BANKMASK(UART_INPUT_BUFFER)
            BANKSEL COMMANDS_COMMAND_ARGUMENT_INDEX
            addwf COMMANDS_COMMAND_ARGUMENT_INDEX, 0
            BANKSEL UART_OUTPUT_LENGTH
            movwf FSR
            
            BANKISEL UART_INPUT_BUFFER
            movf INDF, 0
            movwf BANKMASK(UART_ECHO_BUFFER)
            
            movlw BANKMASK(UART_OUTPUT_BUFFER)
            addwf BANKMASK(UART_OUTPUT_LENGTH), 0
            movwf FSR
            
            movf BANKMASK(UART_ECHO_BUFFER), 0
            movwf INDF
            
            clrf BANKMASK(UART_ECHO_BUFFER)
            incf BANKMASK(UART_OUTPUT_LENGTH)
            BANKSEL COMMANDS_COMMAND_ARGUMENT_INDEX
            incf COMMANDS_COMMAND_ARGUMENT_INDEX
            
            goto commands_echo_command_loop
        commands_echo_command_loop_break:
        goto commands_command_finish
        
    commands_crc_command:
        clrf CRC_VALUE
        
        commands_crc_command_loop:
        BANKSEL COMMANDS_COMMAND_ARGUMENT_INDEX
        movf COMMANDS_COMMAND_ARGUMENT_INDEX, 0
        BANKSEL UART_INPUT_LENGTH
        subwf BANKMASK(UART_INPUT_LENGTH), 0
        btfsc STATUS, 2
        goto commands_crc_command_loop_break
            
            movlw BANKMASK(UART_INPUT_BUFFER)
            BANKSEL COMMANDS_COMMAND_ARGUMENT_INDEX
            addwf COMMANDS_COMMAND_ARGUMENT_INDEX, 0
            BANKSEL UART_OUTPUT_LENGTH
            movwf FSR
            
            BANKISEL UART_INPUT_BUFFER
            movf INDF, 0
            xorwf CRC_VALUE
            call compute_crc
            
            BANKSEL UART_OUTPUT_LENGTH
            incf BANKMASK(UART_OUTPUT_LENGTH)
            BANKSEL COMMANDS_COMMAND_ARGUMENT_INDEX
            incf COMMANDS_COMMAND_ARGUMENT_INDEX
            
            goto commands_crc_command_loop
        commands_crc_command_loop_break:
        
        BANKSEL UART_OUTPUT_BUFFER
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
        
        movlw 7+2
        movwf BANKMASK(UART_OUTPUT_LENGTH)
        
        movf CRC_VALUE, 0
        movwf INT8_STRING_VALUE
        call int8_hex
        
        movf INT8_STRING+0, 0
        movwf BANKMASK(UART_OUTPUT_BUFFER)+7
        
        movf INT8_STRING+1, 0
        movwf BANKMASK(UART_OUTPUT_BUFFER)+8
        
        goto commands_command_finish
        
    commands_empty_command:
        goto commands_command_finish
        
    commands_select_command:
        BANKSEL COMMANDS_COMMAND_RETURN_CODE
        clrf COMMANDS_COMMAND_RETURN_CODE
        
        movf CRC_VALUE
        btfsc STATUS, 2
        goto commands_empty_command
        
        movf CRC_VALUE, 0
        sublw COMMANDS_CRC_CRC
        btfsc STATUS, 2
        goto commands_crc_command
        
        movf CRC_VALUE, 0
        sublw COMMANDS_CRC_ECHO
        btfsc STATUS, 2
        goto commands_echo_command
        
        movf CRC_VALUE, 0
        sublw COMMANDS_CRC_TEMP
        btfsc STATUS, 2
        goto commands_temp_command
        
        movf CRC_VALUE, 0
        sublw COMMANDS_CRC_RH
        btfsc STATUS, 2
        goto commands_rh_command
        
        movlw COMMANDS_CODE_INVALID_COMMAND
        movwf COMMANDS_COMMAND_RETURN_CODE
        goto commands_command_finish
        
    commands_uart_ready:
        BANKSEL COMMANDS_COMMAND_ARGUMENT_INDEX
        clrf CRC_VALUE
        clrf COMMANDS_COMMAND_ARGUMENT_INDEX
        
        commands_uart_ready_loop:
        BANKSEL COMMANDS_COMMAND_ARGUMENT_INDEX
        movf COMMANDS_COMMAND_ARGUMENT_INDEX, 0
        BANKSEL UART_STATE
        subwf BANKMASK(UART_INPUT_LENGTH), 0
        btfsc STATUS, 2
        goto commands_uart_ready_loop_break
            BANKSEL COMMANDS_COMMAND_ARGUMENT_INDEX
            
            BANKISEL UART_INPUT_BUFFER
            movf COMMANDS_COMMAND_ARGUMENT_INDEX, 0
            addlw BANKMASK(UART_INPUT_BUFFER)
            movwf FSR
            
            movf INDF, 0
            sublw 0x20
            btfss STATUS, 2
            goto commands_uart_ready_loop_not_space
                BANKSEL COMMANDS_COMMAND_ARGUMENT_INDEX
                incf COMMANDS_COMMAND_ARGUMENT_INDEX
                goto commands_uart_ready_loop_break
            commands_uart_ready_loop_not_space:
            
            movf INDF, 0
            xorwf CRC_VALUE
            call compute_crc
            
            BANKSEL COMMANDS_COMMAND_ARGUMENT_INDEX
            incf COMMANDS_COMMAND_ARGUMENT_INDEX
            goto commands_uart_ready_loop
        commands_uart_ready_loop_break:
        goto commands_select_command
        
    commands_update:
        BANKSEL UART_STATE
        movf BANKMASK(UART_STATE), 0
        sublw UART_STATE_WAITING
        btfsc STATUS, 2
        goto commands_uart_ready
        return
#endif