# C64 Hybrid Programming with CC65 and Assembly

A Commodore 64 project demonstrating advanced interrupt-driven programming using a hybrid approach of C (CC65) and 6502 assembly language.

## Features

- **Interrupt-Driven Sound System**: Non-blocking sound playback using raster interrupts
- **C API for Sound**: Simple `play_sound(frequency, duration)` function callable from C
- **Low Latency**: ~10ms response time by checking sound requests at both top and bottom raster positions
- **Configurable SID Envelope**: Runtime ADSR (Attack/Decay/Sustain/Release) control
- **Interruptible Sounds**: New sounds immediately replace currently playing sounds
- **Frame Counter**: Accurate timing system for game loops and animations
- **Clean C/Assembly Interface**: Well-documented communication between C and assembly code

## Project Structure

```
src/
├── main.c          # C code: main loop, keyboard handling, play_sound() API
├── irq.s           # Assembly: IRQ handler, SID control, timing
└── ttt.prg         # Compiled C64 program
```

## Building

### Prerequisites
- CC65 compiler suite installed
- Make or manual compilation knowledge

### Compile
```bash
cl65 -t c64 -o ttt.prg main.c irq.s
```

### Run (with VICE emulator)
```bash
x64sc -autostartprgmode 1 ttt.prg
```

## Usage

### Play a Sound from C

```c
// Play a 440Hz tone for 25 frames (~0.5 seconds on PAL)
play_sound(4000, 25);

// Different frequencies and durations
play_sound(2000, 10);   // Low, short beep
play_sound(8000, 50);   // High, 1-second tone
```

### Configure Sound Envelope

Adjust the SID ADSR envelope in `main.c`:

```c
volatile uint8_t sid_attack_decay = 0x20;      // Attack=2, Decay=0
volatile uint8_t sid_sustain_release = 0xF8;   // Sustain=15, Release=8
```

- **High nibble** = Attack (0-15) or Sustain level (0-15)
- **Low nibble** = Decay (0-15) or Release (0-15)

### Keyboard Controls (Demo)

- `1` - Low frequency tone
- `2` - Mid frequency tone
- `3` - High frequency tone
- `4` - Very high frequency tone
- `Q` - Short beep (5 frames)
- `W` - Medium beep (15 frames)
- `E` - Long beep (30 frames)

## Architecture

### C Code Responsibilities
- User interface and keyboard handling
- High-level game/demo logic
- Calling `play_sound()` to request sounds
- Configuring timing and envelope parameters

### Assembly IRQ Handler
- Raster interrupt handling (lines 50 and 208)
- SID register manipulation
- Frame counting and timing
- Sound duration management
- Immediate interrupt acknowledgment

### Communication Protocol

**C → Assembly** (volatile variables):
```c
volatile uint16_t sound_frequency;  // 0 = no request, >0 = play this frequency
volatile uint8_t sound_duration;    // Duration in frames
volatile uint8_t sid_attack_decay;  // ADSR envelope
volatile uint8_t sid_sustain_release;
```

**Assembly → C**:
```c
volatile uint16_t frame_counter;    // Incremented at 50Hz (PAL)
```

## Technical Details

### IRQ Flow

1. **Top Raster (line 50)**:
   - Check for new sound requests
   - Start new sounds immediately (low latency)
   - Update raster to line 208

2. **Bottom Raster (line 208)**:
   - Increment frame counter
   - Check for new sound requests
   - Decrement active sound timer
   - Turn off gate when timer expires
   - Update raster to line 50

### SID Sound System

- **Voice 1** only (can be extended to 3 voices)
- **Waveform**: Triangle ($11)
- **Frequency Range**: 0-65535 (typical music: 100-60000)
- **Duration**: In frames (50 frames ≈ 1 second on PAL)
- **Master Volume**: Fixed at 15 ($0F)

### Timing Reference

- **PAL**: 50 frames/second (~20ms per frame)
- **NTSC**: 60 frames/second (~16.7ms per frame)
- **Interrupt Latency**: Maximum ~10ms (checked twice per frame)

## Key Techniques Demonstrated

1. **Raster Interrupt Setup**
   - Installing custom IRQ vector at $0314/$0315
   - VIC-II interrupt configuration
   - Acknowledgment of VIC interrupts

2. **C/Assembly Integration**
   - `.export`/`.import` directives
   - `extern` declarations in C
   - Volatile variable communication
   - Atomic operations (`sei`/`cli`)

3. **6502 Assembly Optimization**
   - Branch distance management
   - Local vs. global labels
   - Jump vs. branch instructions
   - Register preservation

4. **SID Programming**
   - Frequency registers ($D400/$D401)
   - ADSR envelope ($D405/$D406)
   - Waveform and gate control ($D404)
   - Master volume ($D418)

## Extending This Project

### Add Multiple Voices

The SID has 3 voices. Add variables for voice selection:

```c
volatile uint8_t sound_voice = 0;  // 0=voice1, 1=voice2, 2=voice3
```

Modify IRQ handler to calculate register offsets based on voice.

### Implement Sound Queue

Instead of interrupting sounds, maintain a queue:

```c
typedef struct {
    uint16_t frequency;
    uint8_t duration;
} sound_t;

volatile sound_t sound_queue[8];
volatile uint8_t queue_head, queue_tail;
```

### Add Different Waveforms

Modify the waveform byte in IRQ handler:
- `$11` = Triangle
- `$21` = Sawtooth
- `$41` = Pulse
- `$81` = Noise

### Create Note Table

Map musical notes to frequencies:

```c
const uint16_t note_freq[] = {
    1630,  // C-4
    1728,  // C#4
    1832,  // D-4
    // ... etc
};
```

## Common Issues & Solutions

### Sound Hangs Forever
- **Cause**: Forgot to clear `sound_frequency` after reading
- **Solution**: IRQ clears it immediately after starting sound

### Delayed Response
- **Cause**: Only checking at bottom raster
- **Solution**: Check at both raster positions (lines 50 and 208)

### Build Errors: "Range error"
- **Cause**: Branch instruction target too far
- **Solution**: Use `jmp` instead of conditional branch for long distances

### Sound Doesn't Stop
- **Cause**: Timer not decrementing or gate not cleared
- **Solution**: Ensure timer decrements at bottom raster and gate cleared at zero

## Resources

- [CC65 Documentation](https://cc65.github.io/)
- [C64 Wiki - VIC-II](https://www.c64-wiki.com/wiki/VIC)
- [C64 Wiki - SID](https://www.c64-wiki.com/wiki/SID)
- [6502 Instruction Reference](https://www.masswerk.at/6502/6502_instruction_set.html)

## License

[Choose your license - MIT, GPL, etc.]

## Author

[Your name/handle]

## Acknowledgments

This project was developed through collaborative sessions with GitHub Copilot (Claude Sonnet 4.5), which contributed significantly to the IRQ handler design, C/Assembly integration patterns, debugging workflows, and documentation. Extensive testing performed on VICE emulator (x64sc).
