DasBeep - Beep bug library
==========================


Ultra-lightweight header-only beep pattern generator for embedded systems debugging.


## Beep-Bugging

DasBeep is for "beep-bugging", debugging embedded systems using audio feedback when traditional debugging tools (JTAG, serial console, LEDs) aren't available or practical.


As demonstrated in [this video](https://youtu.be/HwgRZdyvqNw), audio debugging can be incredibly effective for:

  - Embedded systems without displays  
    Get immediate feedback through headphones/speakers
  - Real-time debugging  
    Hear state changes as they happen during audio processing


### See It In Action

A simple Morse code unit that beeps based on the played note/letter.

[![](https://i.ytimg.com/an_webp/wYbnO9P4fbs/mqdefault_6s.webp?du=3000&sqp=CJSIiM8G&rs=AOn4CLCDruetoEg0ab8a4WCzUgFIc4IMdA)](https://youtu.be/wYbnO9P4fbs)

  - Download [Morse Code Oscillator for NTS-1 mkII](https://gbraad.itch.io/morsen-logue)  
    Full implementation using DasBeep to translate MIDI notes to Morse code:

The Korg NTS1 mkII Logue unit is available as source code at [`gbraad-music/morsen`](https://github.com/gbraad-music/morsen).


## Usage

```c
#include "dasbeep.h"

// In your synth/effect class
DasBeep debug_beep;

// Initialize (e.g., in Init())
dasbeep_init(&debug_beep, 48000);

// Trigger a pattern when error occurs
if (error_condition) {
    dasbeep_start(&debug_beep, ".-");  // Error pattern
}

// In render loop, mix debug beep into output
float beep_sample = dasbeep_process(&debug_beep);
output_left += beep_sample;
output_right += beep_sample;
```


## Pattern Format

Patterns are simple strings:
  - `.` = short beep (100ms)
  - `-` = long beep (400ms)
  - ` ` (space) = silence (100ms)

Any other character = short gap (50ms)


## Example Patterns

Create your own:

```c
dasbeep_start(&bug, ".- .-");  // Short-long, pause, short-long
dasbeep_start(&bug, "...");    // Three quick beeps
dasbeep_start(&bug, "---");    // Sustained beep
```


## Optional Features

All features are opt-in to minimize footprint by default.

Morse Code Tables:
```c
#define DASBEEP_WITH_MORSE
#include "dasbeep.h"
```
Adds `dasbeep_morse_alphabet[]` and `dasbeep_morse_numbers[]` lookup tables (~600 bytes).


Pattern Constants:
```c
#define DASBEEP_WITH_PATTERNS
#include "dasbeep.h"
```
Adds `DASBEEP_ERROR_*` and `DASBEEP_SUCCESS` defines (~100 bytes).


### Common Patterns

| Pattern | Description |
|---------|-------------|
| `.` | General error |
| `..` | Validation error |
| `...` | Critical count |
| `.-` | Load failed |
| `-.` | Save failed |
| `---` | Critical error |
| `. .` | Section load fail |
| `.. .` | Deserialize fail |
| `.-.` | Success/confirm |
| `.--` | Warning |



## Integration Examples

### NTS-1 mkII Logue Unit

```cpp
class Synth {
    DasBeep bug_;
    
    inline int8_t Init(const unit_runtime_desc_t* desc) {
        dasbeep_init(&bug_, desc->samplerate);
        
        if (load_failed) {
            dasbeep_start(&bug_, DASBEEP_ERROR_LOAD);
        }
        return k_unit_err_none;
    }
    
    fast_inline void Render(float* out, size_t frames) {
        for (size_t i = 0; i < frames; i++) {
            float sample = /* your synthesis */;
            float debug = dasbeep_process(&bug_);
            
            out[i*2] = sample + debug;     // Left
            out[i*2+1] = sample + debug;   // Right
        }
    }
};
```


### VST Plugin

```cpp
void MyPlugin::processBlock(float** outputs, int numSamples) {
    if (preset_error) {
        dasbeep_start(&debugBeep, ".-");
    }
    
    for (int i = 0; i < numSamples; i++) {
        float beep = dasbeep_process(&debugBeep);
        outputs[0][i] += beep;  // Left
        outputs[1][i] += beep;  // Right
    }
}
```
