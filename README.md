# PitchBind

<p align="center">
  <img src="res/screenshot.png" alt="PitchBind main window" width="720"/>
</p>


PitchBind is a simple app that lets you **map musical notes** (from your microphone or MIDI input) **to keyboard keys**.  
Play a note → a key press is triggered. Perfect for games, creative control, or just experimenting.




---

**Download / Build the app**
   - On Windows, run the installer or compiled `.exe` from the `build/Release` folder.
   - (If you’re a developer: build instructions are below — most users can skip this.)


---

## Tutorial: How To Use PitchBind

### Step 1 — Add a Binding
- Click **“Add Binding”**.  
- A new row appears. Fill in:
  - **Note** → type a musical note name (`C4`, `A#3`, `F#5`, etc).  
  - **Key** → type the keyboard key you want it to press (`W`, `Space`, `Enter`, etc).  
  - **Sustain** → check this if you want the key to be held until silence.

Example:  
- `C4` → `Space`  
- `E4` → `W`  

### Step 2 — Apply Bindings
- Click **“Apply Bindings”**.  
- Your note → key mapping is now active.  
- Play/sing the note or press it on MIDI — the key fires.

### Step 3 — Configure Input
- Click **“Settings”** (top bar).  
- You can:
  - Select your **microphone** (Audio Device).  
  - Or enable **MIDI Input** and pick a MIDI device.  
  - Adjust advanced detection options:
    - **Block Size** → affects detection accuracy/latency.  
    - **Hop Size %** → controls overlap between analysis windows.  
    - **Noise Gate** → ignore very quiet background noise.  
    - **YIN Threshold** → adjust pitch detection sensitivity.  
    - **Min Hz / Max Hz** → limit the pitch detection range.  

A latency estimate is shown at the bottom of the settings window.

### Step 4 — Save and Load Bindings
- Click **File → Save Bindings…** to export a `.json` of your mappings.  
- Click **File → Load Bindings…** to import them back later.  
- Your **last used bindings** are remembered automatically.

---

## Example Workflow

1. Add a binding: `C4 → W`  
2. Add another: `E4 → Space`  
3. Apply bindings.  
4. Sing/play those notes, they trigger `W` and `Space` in your game.  
5. Save your setup as `game_controls.json`.  

---

## Example JSON File

```json
[
  { "midi": 60, "key": "W", "sus": false },
  { "midi": 64, "key": "Space", "sus": true }
]
```

## Supported Key Names

When creating a binding, the **Key** field must use one of the supported names.  
PitchBind translates these into Windows virtual key codes.

### Letters and Numbers
- `A` … `Z`
- `0` … `9`

### Function Keys
- `F1` … `F24`

### Numpad
- `NUM0` or `NUMPAD0`
- `NUM1` … `NUM9`
- `NUM*`, `NUMSTAR`, `NUMMULTIPLY`
- `NUM+`, `NUMPLUS`, `ADD`
- `NUM-`, `NUMMINUS`, `SUBTRACT`
- `NUM.`, `NUMDOT`, `NUMDECIMAL`
- `NUM/`, `NUMSLASH`, `NUMDIVIDE`

### Common Controls
- `SPACE`
- `ENTER` or `RETURN`
- `TAB`
- `ESC` or `ESCAPE`
- `BACKSPACE`, `BKSP`, or `BS`

### Arrow Keys
- `UP`, `DOWN`, `LEFT`, `RIGHT`

### Navigation Keys
- `HOME`, `END`
- `PGUP` or `PAGEUP`
- `PGDN` or `PAGEDOWN`
- `INSERT` or `INS`
- `DELETE` or `DEL`

### Modifiers
- `SHIFT`
- `CTRL` or `CONTROL`
- `ALT`
- `LWIN`, `WIN`, or `META`
- `RWIN`
- `APPS` or `MENU`

### Symbols / OEM Keys
- `-`, `OEM_MINUS`, `HYPHEN`
- `=`, `OEM_PLUS`
- `[`, `OEM_LBRACKET`
- `]`, `OEM_RBRACKET`
- `;`, `OEM_SEMICOLON`
- `'`, `OEM_QUOTE`
- `,`, `OEM_COMMA`
- `.`, `OEM_PERIOD`
- `/`, `OEM_SLASH`
- `\`, `OEM_BACKSLASH`
- `` ` ``, `~`, `OEM_TILDE`

---

 If you type something outside this list, the binding will be ignored.  
Example valid bindings:  
- `C4 → W`  
- `A#3 → SPACE`  
- `F#5 → NUM1` (sustain enabled)
