        .export _my_irq_handler   ; Make visible to C code
        .import _frame_counter    ; Import frame counter from C
        .import _delay_counter    ; Down-counter for delay
        .import _flash_interval   ; Frames between toggles
        .import _period_frames    ; Period length in frames
        .import _sid_attack_decay ; ADSR: attack/decay (high/low nibble)
        .import _sid_sustain_release ; ADSR: sustain/release (high/low nibble)
        .import _sound_frequency  ; 16-bit frequency from C
        .import _sound_duration   ; Duration in frames from C

        .import _border_flash_on  ; experiment, flash border.

        .segment "BSS"
active_sound_timer: .res 1  ; Active sound timer
        .segment "CODE"
        .include "c64.inc"

; IRQ handler: increments frame counter at bottom, decrements delay_counter
; toggles border when delay_counter reaches 0, and resets frame_counter
; when period_frames is reached.
_my_irq_handler:
        ; Save all registers
        pha
        txa
        pha
        tya
        pha

        ; Acknowledge the interrupt immediately
        lda #$ff
        sta VIC_IRR     ; ($d019) clear the interrupt

        ; Check if we're at bottom line
        lda $d012       ; Get current raster line
        cmp #208        ; Are we at the bottom?
        bcc @do_raster   ; If not at bottom, update raster and exit

        ; At bottom line - handle frame counting
        jmp handle_frame_bottom  ; Long jump to frame handling

@do_raster:
        ; At top raster - do top-of-frame tasks
        jsr subroutine_flash_border
        ; jsr subroutine_spriteColor

        ; Check for sound requests at top raster too for faster response
        jmp check_sound_request_top

after_sound_check_top:
        ; Set raster for next interrupt (alternate between top/bottom)
        lda $d012       ; Get current raster line
        cmp #208        ; Are we at the bottom?
        bcc @set_bottom ; If not at bottom, set bottom

        ; At bottom, set top
        lda #50         ; Raster line near top
        .byte $2c       ; BIT absolute to skip next instruction
@set_bottom:
        lda #208        ; Raster line near bottom
        sta $d012
        jmp exit_irq    ; Done with raster, exit

handle_frame_bottom:
        ; Increment 16-bit frame counter
        inc _frame_counter
        bne @no_high
        inc _frame_counter+1
@no_high:

        ; Check for sound request from C first
        jmp check_sound_request

after_sound_check:
        ; Decrement delay counter; if not zero, skip toggle
        dec _delay_counter
        lda _delay_counter
        beq handle_toggle     ; If zero, handle the toggle
        jmp exit_irq         ; Otherwise, we're done

; Separate section for handling the toggle
handle_toggle:

        ; delay_counter reached zero -> reload from flash_interval
        lda _flash_interval
        sta _delay_counter

        ; Toggle border color (black <-> white)
        ; lda $d020
        ; eor #$01
        ; sta $d020

        lda #$0
        sta _frame_counter

        ; Check if frame_counter >= period_frames -> reset frame_counter
check_period:

        lda _frame_counter+1
        cmp _period_frames+1
        bne exit_irq
        lda _frame_counter
        cmp _period_frames
        bcc exit_irq

        ; ; frame_counter >= period_frames, zero it
        lda #0
        sta _frame_counter
        sta _frame_counter+1
        jmp exit_irq

        ; Section removed - raster handling moved up

; Simplified sound check for top raster (only new requests, no timer decrement)
check_sound_request_top:

        ; Check if there's a new sound request (frequency != 0)
        lda _sound_frequency+1
        bne @start_sound_now
        lda _sound_frequency
        bne @start_sound_now

        ; No new request - continue with raster handling
        jmp after_sound_check_top

@start_sound_now:
        jmp start_sound  ; Jump to sound start routine (global label)

; Check if C code requested a sound to play (full version for bottom raster)
check_sound_request:
        ; Check if there's a new sound request (frequency != 0)
        lda _sound_frequency+1
        bne start_sound
        lda _sound_frequency
        bne start_sound

        ; No new request - check if there's an active sound playing
        lda active_sound_timer
        beq sound_done

        ; Active sound - decrement timer
        dec active_sound_timer
        bne sound_done

        ; Timer reached zero - turn off gate and clear waveform
        lda #$00          ; Clear waveform completely (no gate, no waveform)
        sta $D404

        ; Clear the sound_frequency to signal completion
        lda #0
        sta _sound_frequency
        sta _sound_frequency+1
        jmp sound_done

start_sound:
        ; Load duration FIRST (before clearing frequency)
        lda _sound_duration
        sta active_sound_timer

        ; Load frequency from C
        lda _sound_frequency
        sta $D400
        lda _sound_frequency+1
        sta $D401

        ; Clear the request immediately after reading it
        lda #0
        sta _sound_frequency
        sta _sound_frequency+1

        ; Set envelope using C-controlled ADSR values
        lda _sid_attack_decay
        sta $D405
        lda _sid_sustain_release
        sta $D406

        ; Set waveform and gate on
        lda #$11          ; Triangle wave + gate
        sta $D404

        ; Set master volume
        lda #$0F
        sta $D418

sound_done:
        jmp after_sound_check

exit_irq:
        ; Restore all registers
        pla
        tay
        pla
        tax
        pla

        ; Jump to KERNAL's standard interrupt handler
        jmp $EA31

subroutine_flash_border:
        pha
        lda _border_flash_on
        cmp #0
        beq no_flash
        inc $D020
no_flash:
        pla
        rts

subroutine_spriteColor:
        inc $D027