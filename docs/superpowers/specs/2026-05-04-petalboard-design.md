# PetalBoard — Design Spec
**Date:** 2026-05-04

## Overview

PetalBoard is a JUCE-based C++ desktop application (macOS/Windows/Linux) that functions as a real-time virtual guitar pedalboard. It processes live guitar input through a customizable chain of effects and integrates the Claude API to suggest effect settings based on audio file analysis or text descriptions.

---

## Architecture

Three major layers, each with a clear boundary:

### Audio Engine
Runs on a dedicated real-time thread. Receives audio samples from the input device (guitar via audio interface), passes them through the active effects chain in order, and outputs processed audio. Each effect is a `juce::dsp::ProcessorBase` subclass. The chain is an ordered list of effect nodes. Adding, removing, or reordering nodes is performed on the main thread with a lock-free hand-off to the audio thread via `juce::AudioProcessorParameter` atomics — no locks on the hot path.

### UI Layer
Runs on the main thread. Renders the virtual pedalboard canvas (a horizontally scrollable row of pedal components), parameter knobs, preset management panel, and AI suggestion panel. Uses JUCE's `Component` system with a custom `LookAndFeel` — modern layout with analog-style rotary knobs (hybrid aesthetic).

### AI Service
Runs on a background thread. Makes HTTPS calls to the Claude API. Two entry points: audio file analysis and text-to-tone. Both produce the same structured JSON output (proposed preset diff) consumed by the UI suggestion panel.

---

## Effects Chain & Presets

### Built-in Effects (starting set, in default chain order)
1. Tuner — chromatic, always first
2. Noise Gate
3. Compressor
4. Overdrive
5. Distortion
6. EQ — 4-band parametric
7. Chorus
8. Phaser
9. Delay
10. Reverb

### Custom Effects
Users can create a custom effect by composing primitives: LFO, filter (low-pass, high-pass, band-pass), and waveshaper. No scripting in v1 — composable building blocks exposed through a parameter UI. Custom effects implement the same `Pedal` interface as built-ins; the chain treats them identically.

### Presets
A preset is a JSON file storing the ordered effect chain and all parameter values. Stored in `~/Documents/PetalBoard/Presets/`. Factory presets ship with the app (clean, crunch, lead, ambient). Users can save, load, rename, and delete presets from a side panel. The AI suggestion feature can save its result as a new named preset. On startup, PetalBoard restores the last active preset.

---

## AI Integration

### Audio File Analysis Flow
1. User loads an audio file (WAV, MP3, AIFF) via the AI panel
2. PetalBoard extracts a feature summary using JUCE audio format readers: overall RMS, frequency balance (low/mid/high energy ratios), estimated tempo, dynamic range
3. Features are serialized to a structured text description and sent to Claude with a prompt requesting specific effect parameter recommendations
4. Claude returns a JSON response with pedal names and parameter values
5. UI renders the response as a reviewable suggestion panel

### Text-to-Tone Flow
1. User types a description (e.g., "warm blues crunch like SRV", "bright clean with slapback delay")
2. Sent directly to Claude with a system prompt describing available pedals and parameter ranges
3. Claude returns the same JSON format as the audio analysis flow

### Suggestion UI
Both flows produce a proposed preset shown as a diff against the current chain. Each change is listed individually (e.g., "Add Reverb at 25% mix", "Set EQ mid boost to +4dB") with accept/reject toggles. User can accept all, reject all, or cherry-pick. Accepted suggestions are applied to the live chain immediately.

### API Key Management
Stored in the OS keychain (not a config file). Entered once via a settings dialog.

---

## Data Flow & Error Handling

### Real-Time Audio Path
Guitar → audio interface → JUCE audio device → audio callback → effect chain (single pass per buffer) → output device. Buffer size is user-configurable (64–512 samples). Bypassed effects are skipped but retain their position in the chain.

### Preset Persistence
Writes are atomic: write to `.tmp`, then rename. Prevents corruption on crash.

### Error Handling

| Scenario | Behavior |
|---|---|
| Audio device unavailable on launch | Show device selection dialog; open in no-input mode |
| Audio interface disconnect mid-session | Non-blocking banner; pause processing; prompt to reconnect or select device |
| Claude API failure (network, timeout, bad key) | Inline error in AI panel with retry button; audio path unaffected |
| Malformed AI response | Log error; show "couldn't parse suggestions" message; do not apply partial results |

### Testing
- Unit tests: each DSP effect (known input buffer → expected output)
- Unit tests: preset serialization/deserialization round-trip
- Unit tests: AI response JSON parsing
- Manual integration: audio latency measurement, real-time stability under load

---

## Key Decisions

| Decision | Choice | Reason |
|---|---|---|
| Platform | Desktop standalone (macOS/Windows/Linux) | No DAW dependency required |
| Framework | JUCE (C++) | Industry standard for real-time audio; user has C background |
| AI provider | Claude API (cloud) | No local model needed; simpler to ship and maintain |
| UI style | Hybrid — modern layout, analog knobs | User preference |
| API key storage | OS keychain | Security; avoids plaintext config files |
| Preset format | JSON | Human-readable, easy to version and share |
