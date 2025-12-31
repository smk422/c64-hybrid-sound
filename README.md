# C64 Hybrid Sound Programming: CC65 and 6502 Assembly

[![CC65](https://img.shields.io/badge/CC65-C64-blue)](https://cc65.github.io/)
[![6502 Assembly](https://img.shields.io/badge/Assembly-6502-green)](https://en.wikipedia.org/wiki/MOS_Technology_6502)
[![SID Chip](https://img.shields.io/badge/SID-Sound-orange)](https://www.c64-wiki.com/wiki/SID)
[![Retro Computing](https://img.shields.io/badge/Retro-Commodore_64-red)](https://en.wikipedia.org/wiki/Commodore_64)

A Commodore 64 project demonstrating advanced **interrupt-driven sound programming** using a hybrid approach combining **C (CC65)** and **6502 assembly language**. Perfect for retro computing enthusiasts, game developers, and those learning **SID chip programming** and **raster interrupts** on the C64.

## 🎵 What is This?

This project shows how to program the **Commodore 64 SID sound chip** using **raster interrupts** in a hybrid C and assembly environment. It's ideal for:

- **Retro game developers** building C64 games with CC65
- **6502 assembly programmers** learning interrupt-driven programming
- **Commodore 64 enthusiasts** exploring SID chip music and sound effects
- **Computer science students** studying low-level programming and real-time systems

## ✨ Features

- **Interrupt-Driven Sound System**: Non-blocking sound playback using **VIC-II raster interrupts**
- **C API for Sound**: Simple `play_sound(frequency, duration)` function callable from C code
- **Low Latency**: ~10ms response time by checking sound requests at both top and bottom raster positions
- **Configurable SID Envelope**: Runtime **ADSR** (Attack/Decay/Sustain/Release) control for the SID chip
- **Interruptible Sounds**: New sounds immediately replace currently playing sounds
- **Frame Counter**: Accurate timing system for game loops and animations
- **Clean C/Assembly Interface**: Well-documented communication protocol between C and 6502 assembly code
- **CC65 Compatible**: Works seamlessly with the CC65 compiler suite for Commodore 64 development

## 📁 Project Structure

```
c64-hybrid-sound/
├── src/
│   ├── main.c          # C code: main loop, keyboard handling, play_sound() API
│   ├── irq.s           # 6502 Assembly: IRQ handler, SID control, timing
├── build/
│   └── prog.prg        # Compiled C64 program
└── README.md           # This file
```

## 🚀 Getting Started

### Prerequisites
- **CC65 compiler suite** installed ([Download here](https://cc65.github.io/))
- **VICE emulator** (or real Commodore 64 hardware!)
- Basic knowledge of C programming and 6502 assembly (helpful but not required)

### Building Your First C64 Program
```bash
cl65 -t c64 -o prog.prg main.c irq.s
```

### Run (with VICE emulator)
```bash
x64sc -autostartprgmode 1 prog.prg
```

## 🎮 Usage Examples

### Play a Sound from C

```c
// Play a 440Hz tone for 25 frames (~0.5 seconds on PAL Commodore 64)
play_sound(4000, 25);

// Different frequencies and durations for various sound effects
play_sound(2000, 10);   // Low, short beep
play_sound(8000, 50);   // High, 1-second tone
```

### Configure SID Chip Sound Envelope

Adjust the SID ADSR envelope in `main.c` to customize your Commodore 64 sound:

```c
volatile uint8_t sid_attack_decay = 0x20;      // Attack=2, Decay=0
volatile uint8_t sid_sustain_release = 0xF8;   // Sustain=15, Release=8
```

- **High nibble** = Attack (0-15) or Sustain level (0-15)
- **Low nibble** = Decay (0-15) or Release (0-15)

Learn more about [SID chip ADSR parameters](https://www.c64-wiki.com/wiki/SID).

### Keyboard Controls (Interactive Demo)

- `1` - Low frequency tone
- `2` - Mid frequency tone
- `3` - High frequency tone
- `4` - Very high frequency tone
- `Q` - Short beep (5 frames)
- `W` - Medium beep (15 frames)
- `E` - Long beep (30 frames)

## 🏗️ Architecture & Technical Details

### C Code Responsibilities
- User interface and keyboard handling
- High-level game/demo logic for Commodore 64 programs
- Calling `play_sound()` to request sounds from C code
- Configuring timing and envelope parameters for the SID chip

### 6502 Assembly IRQ Handler
- **Raster interrupt handling** (lines 50 and 208)
- **SID register manipulation** ($D400-$D418 memory-mapped I/O)
- Frame counting and timing for accurate gameplay
- Sound duration management
- Immediate interrupt acknowledgment for low-latency response

### Communication Protocol Between C and Assembly

**C → Assembly** (volatile variables):
```c
volatile uint16_t sound_frequency;  // 0 = no request, >0 = play this frequency on SID
volatile uint8_t sound_duration;    // Duration in frames (50 FPS on PAL)
volatile uint8_t sid_attack_decay;  // SID ADSR envelope control
volatile uint8_t sid_sustain_release;
```

**Assembly → C**:
```c
volatile uint16_t frame_counter;    // Incremented at 50Hz (PAL C64)
```

## 🔧 Technical Details: 6502 Assembly & SID Programming

### VIC-II Raster IRQ Flow

1. **Top Raster (line 50)** - VIC-II Interrupt:
   - Check for new sound requests from C code
   - Start new sounds immediately (low latency ~10ms)
   - Update VIC-II raster to line 208

2. **Bottom Raster (line 208)** - VIC-II Interrupt:
   - Increment frame counter for game timing
   - Check for new sound requests again
   - Decrement active sound timer
   - Turn off SID gate when timer expires
   - Update VIC-II raster to line 50

### Commodore 64 SID Sound System Programming

- **Voice 1** only (extendable to all 3 SID voices)
- **Waveform**: Triangle ($11) - other waveforms available on SID chip
- **Frequency Range**: 0-65535 (typical music: 100-60000 for C64)
- **Duration**: In frames (50 frames ≈ 1 second on PAL Commodore 64)
- **Master Volume**: Fixed at 15 ($0F) - adjustable via $D418 register

### Timing Reference for Commodore 64 Programming

- **PAL C64**: 50 frames/second (~20ms per frame)
- **NTSC C64**: 60 frames/second (~16.7ms per frame)
- **Interrupt Latency**: Maximum ~10ms (VIC-II interrupt checked twice per frame)

## 💡 Key Techniques for C64 Development

### 1. Raster Interrupt Setup on Commodore 64
   - Installing custom IRQ vector at $0314/$0315 (Kernal IRQ vector)
   - VIC-II interrupt configuration ($D011, $D012, $D01A registers)
   - Acknowledgment of VIC-II interrupts ($D019)

### 2. C and 6502 Assembly Integration with CC65
   - `.export`/`.import` directives in CA65 assembler
   - `extern` declarations in C for linking with assembly
   - Volatile variable communication protocol
   - Atomic operations with 6502 `sei`/`cli` instructions

### 3. 6502 Assembly Optimization Techniques
   - Branch distance management in 6502 code
   - Local vs. global labels in CA65 assembler
   - Jump vs. branch instructions (`jmp` vs `beq`/`bne`)
   - Register preservation for IRQ handlers

### 4. SID Chip Programming on Commodore 64
   - Frequency registers ($D400/$D401) for Voice 1
   - ADSR envelope registers ($D405/$D406)
   - Waveform and gate control ($D404)
   - Master volume register ($D418)

## 🎯 Extending This C64 Project

### Add Multiple SID Voices

The SID chip has 3 voices. Add variables for voice selection in your C64 program:

```c
volatile uint8_t sound_voice = 0;  // 0=voice1, 1=voice2, 2=voice3
```

Modify IRQ handler to calculate SID register offsets based on voice ($D400, $D407, $D40E).

### Implement Sound Queue for C64 Games

Instead of interrupting sounds, maintain a sound effect queue:

```c
typedef struct {
    uint16_t frequency;
    uint8_t duration;
} sound_t;

volatile sound_t sound_queue[8];
volatile uint8_t queue_head, queue_tail;
```

### Add Different SID Waveforms

Modify the waveform byte in the 6502 IRQ handler for different SID sounds:
- `$11` = Triangle wave
- `$21` = Sawtooth wave
- `$41` = Pulse wave (adjustable width)
- `$81` = Noise (for drums/effects)

### Create Musical Note Table for C64

Map musical notes to SID chip frequencies:

```c
const uint16_t note_freq[] = {
    1630,  // C-4
    1728,  // C#4
    1832,  // D-4
    // ... etc (complete chromatic scale)
};
```

## ⚠️ Common Issues & Solutions

### Sound Hangs Forever on Commodore 64
- **Cause**: Forgot to clear `sound_frequency` after reading in IRQ handler
- **Solution**: IRQ clears it immediately after starting sound on SID

### Delayed Response in C64 Sound
- **Cause**: Only checking at bottom VIC-II raster position
- **Solution**: Check at both raster positions (lines 50 and 208) for low latency

### CC65 Build Errors: "Range error"
- **Cause**: Branch instruction target too far in 6502 assembly
- **Solution**: Use `jmp` instead of conditional branch for long distances in 6502 code

### SID Sound Doesn't Stop
- **Cause**: Timer not decrementing or SID gate not cleared
- **Solution**: Ensure timer decrements at bottom raster and gate cleared at zero

## 📚 Resources & Learning Materials

### Commodore 64 Programming Resources
- [CC65 Compiler Documentation](https://cc65.github.io/) - C compiler for 6502 systems
- [C64 Wiki - VIC-II](https://www.c64-wiki.com/wiki/VIC) - Video chip and raster interrupts
- [C64 Wiki - SID](https://www.c64-wiki.com/wiki/SID) - Sound Interface Device chip
- [6502 Instruction Reference](https://www.masswerk.at/6502/6502_instruction_set.html) - Complete 6502 assembly guide
- [VICE Emulator](https://vice-emu.sourceforge.io/) - Versatile Commodore Emulator

### Related Topics
- Retro computing and vintage hardware programming
- Real-time systems and interrupt-driven programming
- Game development for 8-bit computers
- 6502 assembly language optimization
- Music programming and synthesizer basics

## 🤝 Contributing

Contributions are welcome! Whether you're adding new features, fixing bugs, improving documentation, or sharing your own C64 projects, feel free to:

- Open an issue for bugs or feature requests
- Submit a pull request
- Share your own C64 hybrid programming projects
- Improve the documentation for beginners

## 📝 License

[Choose your license - MIT, GPL, etc.]

## 👤 Author

[Your name/handle]

## 🙏 Acknowledgments

This Commodore 64 hybrid programming project was developed through collaborative sessions with GitHub Copilot (Claude Sonnet 4.5), which contributed significantly to the 6502 IRQ handler design, C/Assembly integration patterns, debugging workflows, and technical documentation. Extensive testing performed on VICE emulator (x64sc).

---

**Keywords**: Commodore 64, C64, CC65, 6502 assembly, SID chip, retro computing, vintage computing, interrupt programming, raster interrupts, VIC-II, game development, retro games, 8-bit programming, assembly language, hybrid programming, sound programming, music programming, embedded systems, real-time systems
