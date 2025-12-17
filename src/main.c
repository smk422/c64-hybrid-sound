typedef unsigned char byte;
typedef unsigned word;

#include <c64.h>
#include <conio.h>
#include <peekpoke.h>
#include <stdint.h>
#include <string.h>

byte borderflash = 0;
byte key;
int i = 0;
int v = 0xD000;
unsigned int x_pos = 100;
byte y_pos = 100;
int delta_y = 1;

// Frame counter incremented by IRQ
volatile uint16_t frame_counter = 0;
// Flash timing: number of frames between border toggles
volatile uint8_t flash_interval = 2;
// Down-counter used by IRQ; reloads from flash_interval when reaches 0
volatile uint8_t delay_counter = 1;
// Total frames in a period after which frame_counter resets
volatile uint16_t period_frames = 100;
// SID envelope control (high nibble = attack/sustain, low nibble =
// decay/release) Write values in hex: 0xAD where A=attack, D=decay; 0xSR where
// S=sustain, R=release
volatile uint8_t sid_attack_decay = 0x20;  // default: fast attack, fast decay
volatile uint8_t sid_sustain_release = 0xF0;  // default: sustain=15, release=0

// Sound playback control - set by play_sound(), read by IRQ
volatile uint16_t sound_frequency = 0;  // 0 = no sound request
volatile uint8_t sound_duration = 0;    // Duration in frames

volatile uint8_t border_flash_on = 0;

// The IRQ handler in assembly
extern void my_irq_handler(void);

// Play a sound with given frequency and duration
// frequency: SID frequency value (0-65535, typical range 100-60000)
// duration: Duration in frames (50 frames = ~1 sec on PAL)
// Note: New sounds will interrupt any currently playing sound
void play_sound(uint16_t frequency, uint8_t duration) {
    // CRITICAL: Set duration first, then frequency
    // The IRQ triggers when it sees frequency != 0
    // Disable interrupts briefly to ensure atomic write
    asm("sei");
    sound_duration = duration;
    sound_frequency = frequency;  // Set this last to trigger the IRQ
    asm("cli");
}

const char sprite_data_baloon[] = {
    0,   127, 0,   1,   255, 192, 3,   255, 224, 3,   231, 224, 7,
    217, 240, 7,   223, 240, 7,   217, 240, 3,   231, 224, 3,   255,
    224, 3,   255, 224, 2,   255, 160, 1,   127, 64,  1,   62,  64,
    0,   156, 128, 0,   156, 128, 0,   73,  0,   0,   73,  0,   0,
    62,  0,   0,   62,  0,   0,   62,  0,   0,   28,  0};

byte* sprite_memory_address = (byte*)0x2000;

int spriteColor = 0;

void setSpriteColor() {
    if (spriteColor < 15)
        spriteColor++;
    else
        spriteColor = 0;

    VIC.spr0_color = spriteColor;

    // set background to other color when sprite is black.
    if (spriteColor == 0) {
        POKE(0xD021, 9);
    } else {
        POKE(0xD021, 0);
    }

    // clrscr();
    textcolor(3);
    gotoxy(0, 24);
    cprintf("Color %02u\n", spriteColor);
}

void rasterWait(void) {
    byte raster;
    do {
        raster = PEEK(v + 18);
        if (borderflash) POKE(0xD020, PEEK(0xD020) + 1);

    } while (raster < 250 || raster > 252);
}

void printText() {
    clrscr();
    textcolor(COLOR_WHITE);
    gotoxy(0, 0);
    cputs("PRESS KEYS TO PLAY SOUNDS:");
    gotoxy(0, 2);
    cputs("1=Low 2=Mid 3=High 4=Higher, 5=Ext.h");
    gotoxy(0, 3);
    cputs("Q=Short W=Med E=Long, R=Longer, T=Ext.l");
}

void main(void) {
    // Disable interrupts
    asm("sei");

    // Set initial raster line to trigger at
    POKE(0xD012, 50);  // Start with top raster line

    // Set up interrupt handler
    POKE(0x314, ((unsigned int)my_irq_handler) & 0xFF);
    POKE(0x315, ((unsigned int)my_irq_handler) >> 8);

    // Enable raster interrupt
    POKE(0xD01A, 1);     // Enable raster interrupt
    POKE(0x53273, 255);  // Clear pending interrupts

    // Enable interrupts
    asm("cli");

    // Clear screen and set up display

    printText();

    memcpy(sprite_memory_address, sprite_data_baloon,
           sizeof(sprite_data_baloon));
    // set address
    POKE(0x07F8, 0x80);
    // Enable sprite 0
    POKE(0xD015, 0x01);
    // Main loop
    while (1) {
        rasterWait();
        // Check for keyboard input
        if (kbhit()) {
            key = cgetc();

            // Play different frequencies
            if (key == '1') {
                play_sound(2000, 2);
            } else if (key == '2') {
                play_sound(4000, 2);
            } else if (key == '3') {
                play_sound(8000, 2);
            } else if (key == '4') {
                play_sound(12000, 2);
            } else if (key == '5') {
                play_sound(16000, 2);
            } else if (key == '6') {
                play_sound(24000, 2);

            } else if (key == 'q' || key == 'Q') {
                play_sound(2000, 5);
            } else if (key == 'w' || key == 'W') {
                play_sound(4000, 15);
            } else if (key == 'e' || key == 'E') {
                play_sound(8000, 30);
            } else if (key == 'r' || key == 'r') {
                play_sound(12000, 45);
            } else if (key == 't' || key == 'T') {
                play_sound(16000, 60);
            } else if (key == 'y' || key == 'Y') {
                play_sound(24000, 90);
            } else if (key == '7') {
                key = '\0';
                borderflash = !borderflash;
            }
        }

        // Set the new sprite position
        if (x_pos < 330) {
            x_pos += 2;
        } else {
            x_pos = 10;
            setSpriteColor();
            play_sound(1000 * (spriteColor + 1), 3);
            border_flash_on = 1;  // parameter to irq.s
        }

        if (x_pos > 30) {
            border_flash_on = 0;
            bordercolor(14);
        }

        if (y_pos < 70) {
            delta_y = 1;
        }
        if (y_pos > 200) {
            delta_y = -1;
        }
        y_pos += delta_y;

        POKE(0xD000, x_pos);
        POKE(0xD001, y_pos);

        // Let the sprite move it's x pos beyound 255
        if (x_pos > 255) {
            POKE(0xD010, PEEK(0xD010) | 0x01);
            POKE(0xD000, x_pos);
        } else
            POKE(0xD010, PEEK(0xD010) & ~0x01);
    }
}