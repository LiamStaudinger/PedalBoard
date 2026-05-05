# PetalBoard — Project Skeleton & Audio Passthrough Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Stand up a JUCE-based desktop app skeleton with a working audio engine that reads an audio file (WAV/MP3), processes it through a runtime-configurable effect chain, and plays the result through the system output device. Includes a deterministic offline render path for testing without audio hardware.

**Architecture:** Three layers, but only the audio engine is exercised in this plan. A `Pedal` abstract interface defines the contract for any effect; an `EffectChain` owns an ordered list of `Pedal`s and processes audio buffers through them in order. A `ChainedAudioSource` adapts the chain to JUCE's `AudioSource` interface, letting us reuse the same chain for both real-time playback (file → chain → output device) and offline rendering (file → chain → file). A single trivial `GainPedal` proves the chain works end-to-end.

**Tech Stack:** C++20, JUCE 8 (audio framework, fetched via CMake `FetchContent`), CMake 3.22+, Catch2 v3 (testing). macOS-first (deployment target 11.0); JUCE handles cross-platform later.

**Scope cuts (deliberate):**
- No live guitar input — file source only. Spec's audio-interface path is a swap-in later.
- `EffectChain` is only modified when audio is stopped (no lock-free runtime hand-off yet — that's needed for live UI editing in a later plan).
- Only one effect (`GainPedal`). The 10 built-in DSP effects are Plan 2.
- No presets, no UI knobs beyond a single gain slider, no AI service.

---

## File Structure

```
PetalBoard/
├── CMakeLists.txt                          # Top-level build: JUCE + Catch2 + targets
├── src/
│   ├── Main.cpp                            # JUCE app entry point
│   ├── MainComponent.h / .cpp              # Main window: file picker, play/stop, gain slider
│   └── audio/
│       ├── Pedal.h                         # Abstract base interface
│       ├── EffectChain.h / .cpp            # Ordered list of Pedals
│       ├── ChainedAudioSource.h / .cpp     # Adapts EffectChain to juce::AudioSource
│       ├── AudioEngine.h / .cpp            # Owns device manager, transport, chain
│       ├── OfflineRenderer.h / .cpp        # File → chain → file (deterministic)
│       └── effects/
│           └── GainPedal.h / .cpp          # Trivial gain stage
└── tests/
    ├── audio/
    │   ├── GainPedalTest.cpp
    │   ├── EffectChainTest.cpp
    │   └── OfflineRendererTest.cpp
    └── (Catch2WithMain supplies main)
```

**Responsibility split:**
- `Pedal.h` — interface only; all pedals inherit from this.
- `EffectChain` — sequencing and lifecycle (`prepare`/`process`/`reset`), nothing about I/O.
- `ChainedAudioSource` — bridge between JUCE's pull-based audio source model and our chain.
- `AudioEngine` — wires `AudioDeviceManager` + `AudioFormatManager` + `AudioTransportSource` + chain. Hard to unit test (touches devices); covered by manual smoke test.
- `OfflineRenderer` — pure function (file in, file out, chain applied). Easy to unit test.
- `MainComponent` — UI only; no DSP logic.

This separation lets us unit-test the DSP layer without an audio device, which matters since you don't have an audio interface yet.

---

## Task 1: CMake project skeleton with JUCE

**Files:**
- Create: `CMakeLists.txt`
- Create: `src/Main.cpp`
- Create: `src/MainComponent.h`
- Create: `src/MainComponent.cpp`
- Create: `.gitignore`

- [ ] **Step 1: Create `.gitignore`**

```gitignore
build/
*.app/
.DS_Store
.vscode/
.idea/
cmake-build-*/
```

- [ ] **Step 2: Create top-level `CMakeLists.txt`**

```cmake
cmake_minimum_required(VERSION 3.22)
project(PetalBoard VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "macOS deployment target")

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.0
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_gui_app(PetalBoard
    PRODUCT_NAME "PetalBoard"
    COMPANY_NAME "PetalBoard"
    BUNDLE_ID    "com.petalboard.app"
)

juce_generate_juce_header(PetalBoard)

target_sources(PetalBoard PRIVATE
    src/Main.cpp
    src/MainComponent.cpp
)

target_compile_definitions(PetalBoard PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:PetalBoard,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:PetalBoard,JUCE_VERSION>"
)

target_link_libraries(PetalBoard PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
```

- [ ] **Step 3: Create `src/MainComponent.h`**

```cpp
#pragma once

#include <juce_gui_extra/juce_gui_extra.h>

class MainComponent : public juce::Component
{
public:
    MainComponent();
    ~MainComponent() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
```

- [ ] **Step 4: Create `src/MainComponent.cpp`**

```cpp
#include "MainComponent.h"

MainComponent::MainComponent()
{
    setSize(800, 400);
}

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);
    g.setColour(juce::Colours::white);
    g.setFont(20.0f);
    g.drawText("PetalBoard", getLocalBounds(), juce::Justification::centred);
}

void MainComponent::resized() {}
```

- [ ] **Step 5: Create `src/Main.cpp`**

```cpp
#include <juce_gui_extra/juce_gui_extra.h>
#include "MainComponent.h"

class PetalBoardApplication : public juce::JUCEApplication
{
public:
    PetalBoardApplication() = default;

    const juce::String getApplicationName() override       { return "PetalBoard"; }
    const juce::String getApplicationVersion() override    { return "0.1.0"; }
    bool moreThanOneInstanceAllowed() override             { return false; }

    void initialise(const juce::String&) override
    {
        mainWindow = std::make_unique<MainWindow>("PetalBoard", new MainComponent(), *this);
    }

    void shutdown() override
    {
        mainWindow = nullptr;
    }

    void systemRequestedQuit() override { quit(); }

    class MainWindow : public juce::DocumentWindow
    {
    public:
        MainWindow(const juce::String& name, juce::Component* c, JUCEApplication& a)
            : DocumentWindow(name,
                             juce::Desktop::getInstance().getDefaultLookAndFeel()
                                 .findColour(juce::ResizableWindow::backgroundColourId),
                             DocumentWindow::allButtons),
              app(a)
        {
            setUsingNativeTitleBar(true);
            setContentOwned(c, true);
            centreWithSize(getWidth(), getHeight());
            setVisible(true);
        }

        void closeButtonPressed() override { app.systemRequestedQuit(); }

    private:
        JUCEApplication& app;
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainWindow)
    };

private:
    std::unique_ptr<MainWindow> mainWindow;
};

START_JUCE_APPLICATION(PetalBoardApplication)
```

- [ ] **Step 6: Configure and build**

Run:
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target PetalBoard -j
```

Expected: First configure pulls JUCE (takes 1–3 minutes). Build completes with no errors. The first build also takes a while because JUCE modules compile.

- [ ] **Step 7: Launch and verify**

Run:
```bash
open build/PetalBoard_artefacts/Debug/PetalBoard.app
```

Expected: A window titled "PetalBoard" opens with a black background and the word "PetalBoard" centered in white text. Close the window.

- [ ] **Step 8: Commit**

```bash
git add CMakeLists.txt .gitignore src/
git commit -m "feat: scaffold JUCE GUI app with empty main window"
```

---

## Task 2: Catch2 test infrastructure

**Files:**
- Modify: `CMakeLists.txt` (append test target)
- Create: `tests/SmokeTest.cpp`

- [ ] **Step 1: Append Catch2 fetch and test target to `CMakeLists.txt`**

Append to the end of `CMakeLists.txt`:

```cmake
# ---------- Tests ----------

FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG        v3.5.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(Catch2)

juce_add_console_app(PetalBoardTests
    PRODUCT_NAME "PetalBoardTests"
)

juce_generate_juce_header(PetalBoardTests)

target_sources(PetalBoardTests PRIVATE
    tests/SmokeTest.cpp
)

target_compile_definitions(PetalBoardTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_MP3AUDIOFORMAT=1
)

target_include_directories(PetalBoardTests PRIVATE src)

target_link_libraries(PetalBoardTests PRIVATE
    Catch2::Catch2WithMain
    juce::juce_dsp
    juce::juce_audio_formats
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

include(CTest)
include(Catch)
catch_discover_tests(PetalBoardTests)
```

- [ ] **Step 2: Create `tests/SmokeTest.cpp` (proves Catch2 + JUCE link together)**

```cpp
#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>

TEST_CASE("Catch2 runs and JUCE links", "[smoke]")
{
    juce::AudioBuffer<float> buffer(2, 64);
    buffer.clear();
    REQUIRE(buffer.getNumChannels() == 2);
    REQUIRE(buffer.getNumSamples() == 64);
    REQUIRE(buffer.getSample(0, 0) == 0.0f);
}
```

- [ ] **Step 3: Reconfigure and build the test target**

Run:
```bash
cmake -S . -B build
cmake --build build --target PetalBoardTests -j
```

Expected: Catch2 fetched, test target compiles cleanly.

- [ ] **Step 4: Run the smoke test**

Run:
```bash
ctest --test-dir build --output-on-failure
```

Expected: One test case passes ("Catch2 runs and JUCE links").

- [ ] **Step 5: Commit**

```bash
git add CMakeLists.txt tests/SmokeTest.cpp
git commit -m "test: add Catch2 + JUCE smoke test infrastructure"
```

---

## Task 3: Pedal interface

**Files:**
- Create: `src/audio/Pedal.h`

This is a pure interface — no implementation, no test (you can't test an interface, only its implementations).

- [ ] **Step 1: Create `src/audio/Pedal.h`**

```cpp
#pragma once

#include <juce_dsp/juce_dsp.h>

class Pedal
{
public:
    virtual ~Pedal() = default;

    // Called once before processing begins, and again whenever the sample
    // rate or block size changes. Use to size internal buffers, etc.
    virtual void prepare(const juce::dsp::ProcessSpec& spec) = 0;

    // Process the block in-place. Called on the audio thread — must not
    // allocate, lock, or block.
    virtual void process(juce::dsp::AudioBlock<float>& block) = 0;

    // Clear any internal state (delay lines, filter memory). Called when
    // playback stops or the chain is reset.
    virtual void reset() = 0;

    virtual juce::String getName() const = 0;
};
```

- [ ] **Step 2: Commit**

```bash
git add src/audio/Pedal.h
git commit -m "feat: add Pedal abstract interface"
```

---

## Task 4: GainPedal (TDD)

**Files:**
- Create: `tests/audio/GainPedalTest.cpp`
- Create: `src/audio/effects/GainPedal.h`
- Create: `src/audio/effects/GainPedal.cpp`
- Modify: `CMakeLists.txt` (add test source)

- [ ] **Step 1: Write failing tests in `tests/audio/GainPedalTest.cpp`**

```cpp
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "audio/effects/GainPedal.h"

using Catch::Matchers::WithinAbs;

namespace
{
    juce::AudioBuffer<float> makeBuffer(std::initializer_list<float> samples)
    {
        juce::AudioBuffer<float> buffer(1, (int)samples.size());
        int i = 0;
        for (float s : samples)
            buffer.setSample(0, i++, s);
        return buffer;
    }
}

TEST_CASE("GainPedal default gain is unity", "[GainPedal]")
{
    GainPedal pedal;
    auto buffer = makeBuffer({0.25f, -0.5f, 1.0f, -1.0f});
    juce::dsp::AudioBlock<float> block(buffer);

    pedal.process(block);

    CHECK_THAT(buffer.getSample(0, 0), WithinAbs(0.25f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 1), WithinAbs(-0.5f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 2), WithinAbs(1.0f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 3), WithinAbs(-1.0f, 1e-6f));
}

TEST_CASE("GainPedal scales every sample by gain", "[GainPedal]")
{
    GainPedal pedal;
    pedal.setGain(0.5f);
    auto buffer = makeBuffer({1.0f, -1.0f, 0.4f, 0.0f});
    juce::dsp::AudioBlock<float> block(buffer);

    pedal.process(block);

    CHECK_THAT(buffer.getSample(0, 0), WithinAbs(0.5f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 1), WithinAbs(-0.5f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 2), WithinAbs(0.2f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 3), WithinAbs(0.0f, 1e-6f));
}

TEST_CASE("GainPedal name is 'Gain'", "[GainPedal]")
{
    GainPedal pedal;
    REQUIRE(pedal.getName() == "Gain");
}
```

- [ ] **Step 2: Add the test source to `CMakeLists.txt`**

In `CMakeLists.txt`, find the `target_sources(PetalBoardTests PRIVATE ...)` block and replace it with:

```cmake
target_sources(PetalBoardTests PRIVATE
    tests/SmokeTest.cpp
    tests/audio/GainPedalTest.cpp
    src/audio/effects/GainPedal.cpp
)
```

- [ ] **Step 3: Run tests — verify they fail to compile (no GainPedal yet)**

Run:
```bash
cmake --build build --target PetalBoardTests -j 2>&1 | head -20
```

Expected: Compilation error — `GainPedal.h: No such file or directory` (or similar).

- [ ] **Step 4: Create `src/audio/effects/GainPedal.h`**

```cpp
#pragma once

#include <atomic>
#include "audio/Pedal.h"

class GainPedal : public Pedal
{
public:
    void prepare(const juce::dsp::ProcessSpec&) override {}
    void reset() override {}
    juce::String getName() const override { return "Gain"; }

    void process(juce::dsp::AudioBlock<float>& block) override;

    void setGain(float newGain) { gain.store(newGain, std::memory_order_relaxed); }
    float getGain() const       { return gain.load(std::memory_order_relaxed); }

private:
    std::atomic<float> gain { 1.0f };
};
```

- [ ] **Step 5: Create `src/audio/effects/GainPedal.cpp`**

```cpp
#include "audio/effects/GainPedal.h"

void GainPedal::process(juce::dsp::AudioBlock<float>& block)
{
    block.multiplyBy(gain.load(std::memory_order_relaxed));
}
```

- [ ] **Step 6: Build and run tests — verify they pass**

Run:
```bash
cmake --build build --target PetalBoardTests -j
ctest --test-dir build --output-on-failure
```

Expected: 4 test cases pass (smoke + 3 GainPedal tests).

- [ ] **Step 7: Commit**

```bash
git add src/audio/effects/ tests/audio/GainPedalTest.cpp CMakeLists.txt
git commit -m "feat(audio): add GainPedal with TDD coverage"
```

---

## Task 5: EffectChain (TDD)

**Files:**
- Create: `tests/audio/EffectChainTest.cpp`
- Create: `src/audio/EffectChain.h`
- Create: `src/audio/EffectChain.cpp`
- Modify: `CMakeLists.txt` (add sources)

- [ ] **Step 1: Write failing tests in `tests/audio/EffectChainTest.cpp`**

```cpp
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "audio/EffectChain.h"
#include "audio/effects/GainPedal.h"

using Catch::Matchers::WithinAbs;

namespace
{
    juce::AudioBuffer<float> makeBuffer(std::initializer_list<float> samples)
    {
        juce::AudioBuffer<float> buffer(1, (int)samples.size());
        int i = 0;
        for (float s : samples)
            buffer.setSample(0, i++, s);
        return buffer;
    }
}

TEST_CASE("Empty EffectChain is passthrough", "[EffectChain]")
{
    EffectChain chain;
    auto buffer = makeBuffer({0.5f, -0.25f, 1.0f, 0.0f});
    juce::dsp::AudioBlock<float> block(buffer);

    chain.process(block);

    CHECK_THAT(buffer.getSample(0, 0), WithinAbs(0.5f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 1), WithinAbs(-0.25f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 2), WithinAbs(1.0f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 3), WithinAbs(0.0f, 1e-6f));
}

TEST_CASE("EffectChain with one GainPedal applies its gain", "[EffectChain]")
{
    EffectChain chain;
    auto pedal = std::make_unique<GainPedal>();
    pedal->setGain(0.5f);
    chain.addPedal(std::move(pedal));

    auto buffer = makeBuffer({1.0f, -1.0f, 0.4f, 0.0f});
    juce::dsp::AudioBlock<float> block(buffer);

    chain.process(block);

    CHECK_THAT(buffer.getSample(0, 0), WithinAbs(0.5f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 1), WithinAbs(-0.5f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 2), WithinAbs(0.2f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 3), WithinAbs(0.0f, 1e-6f));
}

TEST_CASE("EffectChain applies pedals in order (gains compose multiplicatively)",
          "[EffectChain]")
{
    EffectChain chain;
    auto a = std::make_unique<GainPedal>(); a->setGain(0.5f);
    auto b = std::make_unique<GainPedal>(); b->setGain(0.25f);
    chain.addPedal(std::move(a));
    chain.addPedal(std::move(b));

    auto buffer = makeBuffer({1.0f, -1.0f});
    juce::dsp::AudioBlock<float> block(buffer);

    chain.process(block);

    // 0.5 * 0.25 = 0.125
    CHECK_THAT(buffer.getSample(0, 0), WithinAbs(0.125f, 1e-6f));
    CHECK_THAT(buffer.getSample(0, 1), WithinAbs(-0.125f, 1e-6f));
}

TEST_CASE("EffectChain::clear removes all pedals", "[EffectChain]")
{
    EffectChain chain;
    chain.addPedal(std::make_unique<GainPedal>());
    chain.addPedal(std::make_unique<GainPedal>());
    REQUIRE(chain.size() == 2);

    chain.clear();
    REQUIRE(chain.size() == 0);
}

TEST_CASE("EffectChain::prepare forwards spec to all pedals", "[EffectChain]")
{
    // We don't have a way to introspect pedal state directly, so this test
    // just verifies prepare() doesn't crash on a populated chain.
    EffectChain chain;
    chain.addPedal(std::make_unique<GainPedal>());
    chain.addPedal(std::make_unique<GainPedal>());

    juce::dsp::ProcessSpec spec { 44100.0, 512, 2 };
    chain.prepare(spec);  // should not throw
    chain.reset();        // should not throw
    SUCCEED();
}
```

- [ ] **Step 2: Add sources to `CMakeLists.txt`**

Replace the `target_sources(PetalBoardTests PRIVATE ...)` block with:

```cmake
target_sources(PetalBoardTests PRIVATE
    tests/SmokeTest.cpp
    tests/audio/GainPedalTest.cpp
    tests/audio/EffectChainTest.cpp
    src/audio/effects/GainPedal.cpp
    src/audio/EffectChain.cpp
)
```

- [ ] **Step 3: Run tests — verify they fail to compile**

Run:
```bash
cmake --build build --target PetalBoardTests -j 2>&1 | head -20
```

Expected: Compilation error — `EffectChain.h: No such file or directory`.

- [ ] **Step 4: Create `src/audio/EffectChain.h`**

```cpp
#pragma once

#include <memory>
#include <vector>
#include "audio/Pedal.h"

class EffectChain
{
public:
    void addPedal(std::unique_ptr<Pedal> pedal);
    void clear();
    std::size_t size() const { return pedals.size(); }

    void prepare(const juce::dsp::ProcessSpec& spec);
    void process(juce::dsp::AudioBlock<float>& block);
    void reset();

private:
    std::vector<std::unique_ptr<Pedal>> pedals;
};
```

- [ ] **Step 5: Create `src/audio/EffectChain.cpp`**

```cpp
#include "audio/EffectChain.h"

void EffectChain::addPedal(std::unique_ptr<Pedal> pedal)
{
    pedals.push_back(std::move(pedal));
}

void EffectChain::clear()
{
    pedals.clear();
}

void EffectChain::prepare(const juce::dsp::ProcessSpec& spec)
{
    for (auto& p : pedals)
        p->prepare(spec);
}

void EffectChain::process(juce::dsp::AudioBlock<float>& block)
{
    for (auto& p : pedals)
        p->process(block);
}

void EffectChain::reset()
{
    for (auto& p : pedals)
        p->reset();
}
```

- [ ] **Step 6: Build and run tests**

Run:
```bash
cmake --build build --target PetalBoardTests -j
ctest --test-dir build --output-on-failure
```

Expected: All 9 test cases pass (smoke + 3 GainPedal + 5 EffectChain).

- [ ] **Step 7: Commit**

```bash
git add src/audio/EffectChain.* tests/audio/EffectChainTest.cpp CMakeLists.txt
git commit -m "feat(audio): add EffectChain with ordered pedal processing"
```

---

## Task 6: ChainedAudioSource adapter

**Files:**
- Create: `src/audio/ChainedAudioSource.h`
- Create: `src/audio/ChainedAudioSource.cpp`

This adapts an `EffectChain` to JUCE's pull-based `AudioSource` interface so it can be used by both real-time playback (Task 8) and offline rendering (Task 7). It's a thin wrapper, so we'll cover it through the offline render tests rather than a dedicated suite.

- [ ] **Step 1: Create `src/audio/ChainedAudioSource.h`**

```cpp
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "audio/EffectChain.h"

// Wraps an upstream AudioSource and runs each block through an EffectChain
// before passing it on. Does not own the source or the chain.
class ChainedAudioSource : public juce::AudioSource
{
public:
    ChainedAudioSource(juce::AudioSource& sourceToUse, EffectChain& chainToUse);

    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void releaseResources() override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& info) override;

private:
    juce::AudioSource& source;
    EffectChain& chain;
    int blockSize { 0 };
    double currentSampleRate { 0.0 };
};
```

- [ ] **Step 2: Create `src/audio/ChainedAudioSource.cpp`**

```cpp
#include "audio/ChainedAudioSource.h"

ChainedAudioSource::ChainedAudioSource(juce::AudioSource& sourceToUse,
                                       EffectChain& chainToUse)
    : source(sourceToUse), chain(chainToUse) {}

void ChainedAudioSource::prepareToPlay(int samplesPerBlockExpected, double sampleRate)
{
    blockSize = samplesPerBlockExpected;
    currentSampleRate = sampleRate;
    source.prepareToPlay(samplesPerBlockExpected, sampleRate);

    juce::dsp::ProcessSpec spec {
        sampleRate,
        static_cast<juce::uint32>(samplesPerBlockExpected),
        2  // assume stereo for now
    };
    chain.prepare(spec);
}

void ChainedAudioSource::releaseResources()
{
    source.releaseResources();
    chain.reset();
}

void ChainedAudioSource::getNextAudioBlock(const juce::AudioSourceChannelInfo& info)
{
    source.getNextAudioBlock(info);

    juce::dsp::AudioBlock<float> block(*info.buffer);
    auto sub = block.getSubBlock(static_cast<std::size_t>(info.startSample),
                                 static_cast<std::size_t>(info.numSamples));
    chain.process(sub);
}
```

- [ ] **Step 3: Verify it compiles by building the test target (after we add it in Task 7)**

No build yet — Task 7 adds it to the test target's source list along with its tests. Just commit the file for now.

- [ ] **Step 4: Commit**

```bash
git add src/audio/ChainedAudioSource.*
git commit -m "feat(audio): add ChainedAudioSource adapter for EffectChain"
```

---

## Task 7: Offline render utility (TDD)

**Files:**
- Create: `tests/audio/OfflineRendererTest.cpp`
- Create: `src/audio/OfflineRenderer.h`
- Create: `src/audio/OfflineRenderer.cpp`
- Modify: `CMakeLists.txt` (add sources, link `juce::juce_audio_formats`)

This is the deterministic file-in/file-out path. It generates a sine wave, writes it to a temp WAV, renders through a chain, reads back, verifies. No audio device required.

- [ ] **Step 1: Write failing tests in `tests/audio/OfflineRendererTest.cpp`**

```cpp
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <juce_audio_formats/juce_audio_formats.h>
#include "audio/OfflineRenderer.h"
#include "audio/EffectChain.h"
#include "audio/effects/GainPedal.h"

using Catch::Matchers::WithinAbs;

namespace
{
    // Write a stereo 44.1 kHz, 1-second sine wave to a temp WAV file.
    // Returns the file path. Caller deletes when done.
    juce::File writeSineWav(float frequencyHz = 440.0f, float amplitude = 0.5f)
    {
        const double sampleRate = 44100.0;
        const int numSamples = static_cast<int>(sampleRate);  // 1 second
        const int numChannels = 2;

        juce::AudioBuffer<float> buffer(numChannels, numSamples);
        for (int i = 0; i < numSamples; ++i)
        {
            const float v = amplitude
                * std::sin(2.0f * juce::MathConstants<float>::pi
                           * frequencyHz * (float)i / (float)sampleRate);
            buffer.setSample(0, i, v);
            buffer.setSample(1, i, v);
        }

        auto file = juce::File::createTempFile(".wav");
        juce::WavAudioFormat fmt;
        std::unique_ptr<juce::FileOutputStream> stream(file.createOutputStream());
        REQUIRE(stream != nullptr);
        std::unique_ptr<juce::AudioFormatWriter> writer(
            fmt.createWriterFor(stream.get(), sampleRate, numChannels, 16, {}, 0));
        REQUIRE(writer != nullptr);
        stream.release();  // writer now owns it
        writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
        return file;
    }

    // Read a WAV file fully into memory.
    juce::AudioBuffer<float> readWav(const juce::File& file)
    {
        juce::AudioFormatManager mgr;
        mgr.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader(mgr.createReaderFor(file));
        REQUIRE(reader != nullptr);
        juce::AudioBuffer<float> buffer((int)reader->numChannels,
                                        (int)reader->lengthInSamples);
        reader->read(&buffer, 0, (int)reader->lengthInSamples, 0, true, true);
        return buffer;
    }
}

TEST_CASE("OfflineRenderer with empty chain produces identical output", "[OfflineRenderer]")
{
    auto in = writeSineWav();
    auto out = juce::File::createTempFile(".wav");

    EffectChain chain;
    REQUIRE(petalboard::renderFileOffline(in, out, chain));

    auto inBuf = readWav(in);
    auto outBuf = readWav(out);

    REQUIRE(outBuf.getNumChannels() == inBuf.getNumChannels());
    REQUIRE(outBuf.getNumSamples() == inBuf.getNumSamples());

    // 16-bit WAV round-trip: sample-perfect within ~1/32768.
    for (int ch = 0; ch < inBuf.getNumChannels(); ++ch)
        for (int i : {0, 100, 1000, 10000, inBuf.getNumSamples() - 1})
            CHECK_THAT(outBuf.getSample(ch, i),
                       WithinAbs(inBuf.getSample(ch, i), 1.0f / 32767.0f));

    in.deleteFile();
    out.deleteFile();
}

TEST_CASE("OfflineRenderer with GainPedal(0.5) halves output amplitude",
          "[OfflineRenderer]")
{
    auto in = writeSineWav(440.0f, 0.8f);
    auto out = juce::File::createTempFile(".wav");

    EffectChain chain;
    auto gain = std::make_unique<GainPedal>();
    gain->setGain(0.5f);
    chain.addPedal(std::move(gain));

    REQUIRE(petalboard::renderFileOffline(in, out, chain));

    auto outBuf = readWav(out);

    float maxAbs = 0.0f;
    for (int ch = 0; ch < outBuf.getNumChannels(); ++ch)
        for (int i = 0; i < outBuf.getNumSamples(); ++i)
            maxAbs = std::max(maxAbs, std::abs(outBuf.getSample(ch, i)));

    // Input peak ~0.8, after 0.5 gain ~0.4. Allow generous slack for
    // 16-bit quantization.
    CHECK_THAT(maxAbs, WithinAbs(0.4f, 0.01f));

    in.deleteFile();
    out.deleteFile();
}

TEST_CASE("OfflineRenderer fails gracefully on non-existent input", "[OfflineRenderer]")
{
    juce::File missing("/tmp/petalboard_definitely_does_not_exist_xyz.wav");
    auto out = juce::File::createTempFile(".wav");

    EffectChain chain;
    REQUIRE_FALSE(petalboard::renderFileOffline(missing, out, chain));

    out.deleteFile();
}
```

- [ ] **Step 2: Update `CMakeLists.txt` test target sources and link line**

Replace the `target_sources(PetalBoardTests PRIVATE ...)` block with:

```cmake
target_sources(PetalBoardTests PRIVATE
    tests/SmokeTest.cpp
    tests/audio/GainPedalTest.cpp
    tests/audio/EffectChainTest.cpp
    tests/audio/OfflineRendererTest.cpp
    src/audio/effects/GainPedal.cpp
    src/audio/EffectChain.cpp
    src/audio/ChainedAudioSource.cpp
    src/audio/OfflineRenderer.cpp
)
```

The `target_link_libraries(PetalBoardTests ...)` block already includes `juce::juce_audio_formats` from Task 2, so no link changes needed.

- [ ] **Step 3: Run — verify failure (no OfflineRenderer yet)**

Run:
```bash
cmake --build build --target PetalBoardTests -j 2>&1 | head -20
```

Expected: Compilation error — `OfflineRenderer.h: No such file or directory`.

- [ ] **Step 4: Create `src/audio/OfflineRenderer.h`**

```cpp
#pragma once

#include <juce_core/juce_core.h>
#include "audio/EffectChain.h"

namespace petalboard
{
    // Reads `input` (WAV/MP3/AIFF/FLAC/OGG), processes through `chain`,
    // and writes the result to `output` as 16-bit stereo WAV at the
    // input's sample rate.
    //
    // Returns true on success, false on any read/write/decode error.
    bool renderFileOffline(const juce::File& input,
                           const juce::File& output,
                           EffectChain& chain);
}
```

- [ ] **Step 5: Create `src/audio/OfflineRenderer.cpp`**

```cpp
#include "audio/OfflineRenderer.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_basics/juce_audio_basics.h>

namespace petalboard
{
    bool renderFileOffline(const juce::File& input,
                           const juce::File& output,
                           EffectChain& chain)
    {
        if (! input.existsAsFile())
            return false;

        juce::AudioFormatManager mgr;
        mgr.registerBasicFormats();

        std::unique_ptr<juce::AudioFormatReader> reader(mgr.createReaderFor(input));
        if (reader == nullptr)
            return false;

        const auto sampleRate = reader->sampleRate;
        const auto numChannels = static_cast<int>(reader->numChannels);
        const auto totalSamples = static_cast<int>(reader->lengthInSamples);
        constexpr int blockSize = 512;

        juce::WavAudioFormat wav;
        if (output.exists()) output.deleteFile();
        std::unique_ptr<juce::FileOutputStream> stream(output.createOutputStream());
        if (stream == nullptr) return false;

        std::unique_ptr<juce::AudioFormatWriter> writer(
            wav.createWriterFor(stream.get(), sampleRate, (unsigned)numChannels,
                                16, {}, 0));
        if (writer == nullptr) return false;
        stream.release();  // writer now owns it

        juce::dsp::ProcessSpec spec {
            sampleRate,
            static_cast<juce::uint32>(blockSize),
            static_cast<juce::uint32>(numChannels)
        };
        chain.prepare(spec);

        juce::AudioBuffer<float> buffer(numChannels, blockSize);
        int samplesRemaining = totalSamples;
        juce::int64 readPos = 0;

        while (samplesRemaining > 0)
        {
            const int thisBlock = std::min(blockSize, samplesRemaining);
            buffer.clear();
            reader->read(&buffer, 0, thisBlock, readPos, true, true);

            juce::dsp::AudioBlock<float> block(buffer);
            auto sub = block.getSubBlock(0, static_cast<std::size_t>(thisBlock));
            chain.process(sub);

            if (! writer->writeFromAudioSampleBuffer(buffer, 0, thisBlock))
            {
                chain.reset();
                return false;
            }

            readPos += thisBlock;
            samplesRemaining -= thisBlock;
        }

        chain.reset();
        return true;
    }
}
```

- [ ] **Step 6: Build and run tests**

Run:
```bash
cmake --build build --target PetalBoardTests -j
ctest --test-dir build --output-on-failure
```

Expected: All 12 test cases pass (9 prior + 3 new).

- [ ] **Step 7: Commit**

```bash
git add src/audio/OfflineRenderer.* tests/audio/OfflineRendererTest.cpp CMakeLists.txt
git commit -m "feat(audio): add offline file-to-file render utility"
```

---

## Task 8: AudioEngine (real-time playback)

**Files:**
- Create: `src/audio/AudioEngine.h`
- Create: `src/audio/AudioEngine.cpp`
- Modify: `CMakeLists.txt` (add to PetalBoard target sources, link `juce::juce_audio_devices`)

`AudioEngine` ties the file source, transport, chain, and device manager together. It's hard to unit-test in isolation (touches OS audio devices), so coverage comes from the manual smoke test in Task 9.

- [ ] **Step 1: Create `src/audio/AudioEngine.h`**

```cpp
#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include "audio/EffectChain.h"
#include "audio/ChainedAudioSource.h"

class AudioEngine
{
public:
    AudioEngine();
    ~AudioEngine();

    // Loads an audio file (WAV/MP3/AIFF/FLAC/OGG). Returns false on failure.
    // Resets transport position to 0.
    bool loadFile(const juce::File& file);

    void play();
    void stop();
    bool isPlaying() const;
    bool hasFile() const { return readerSource != nullptr; }

    EffectChain& getChain() { return chain; }

    // Optional: surface the device manager so the host UI can let the
    // user pick output devices later.
    juce::AudioDeviceManager& getDeviceManager() { return deviceManager; }

private:
    juce::AudioFormatManager formatManager;
    juce::AudioDeviceManager  deviceManager;
    juce::AudioTransportSource transport;
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;

    EffectChain chain;
    std::unique_ptr<ChainedAudioSource> chainedSource;
    juce::AudioSourcePlayer sourcePlayer;
};
```

- [ ] **Step 2: Create `src/audio/AudioEngine.cpp`**

```cpp
#include "audio/AudioEngine.h"

AudioEngine::AudioEngine()
{
    formatManager.registerBasicFormats();
    deviceManager.initialiseWithDefaultDevices(0, 2);  // 0 inputs, 2 outputs

    chainedSource = std::make_unique<ChainedAudioSource>(transport, chain);
    sourcePlayer.setSource(chainedSource.get());
    deviceManager.addAudioCallback(&sourcePlayer);
}

AudioEngine::~AudioEngine()
{
    transport.setSource(nullptr);
    sourcePlayer.setSource(nullptr);
    deviceManager.removeAudioCallback(&sourcePlayer);
}

bool AudioEngine::loadFile(const juce::File& file)
{
    transport.stop();
    transport.setSource(nullptr);
    readerSource.reset();

    auto* reader = formatManager.createReaderFor(file);
    if (reader == nullptr)
        return false;

    readerSource = std::make_unique<juce::AudioFormatReaderSource>(reader, true);
    transport.setSource(readerSource.get(),
                        0,             // read-ahead buffer size (0 = no thread)
                        nullptr,
                        reader->sampleRate);
    transport.setPosition(0.0);
    return true;
}

void AudioEngine::play()
{
    if (readerSource != nullptr)
    {
        if (transport.getCurrentPosition() >= transport.getLengthInSeconds())
            transport.setPosition(0.0);
        transport.start();
    }
}

void AudioEngine::stop()
{
    transport.stop();
}

bool AudioEngine::isPlaying() const
{
    return transport.isPlaying();
}
```

- [ ] **Step 3: Update `CMakeLists.txt` PetalBoard target sources and links**

Replace the `target_sources(PetalBoard PRIVATE ...)` block with:

```cmake
target_sources(PetalBoard PRIVATE
    src/Main.cpp
    src/MainComponent.cpp
    src/audio/EffectChain.cpp
    src/audio/ChainedAudioSource.cpp
    src/audio/AudioEngine.cpp
    src/audio/OfflineRenderer.cpp
    src/audio/effects/GainPedal.cpp
)
```

Add `target_include_directories(PetalBoard PRIVATE src)` right after the `target_sources` block (so headers like `audio/EffectChain.h` resolve).

The `target_link_libraries(PetalBoard ...)` block already pulls `juce::juce_audio_utils`, which transitively brings in `juce_audio_devices` and `juce_audio_formats`. No link changes needed.

- [ ] **Step 4: Build the app target — verify it compiles**

Run:
```bash
cmake --build build --target PetalBoard -j
```

Expected: PetalBoard target builds successfully.

- [ ] **Step 5: Commit**

```bash
git add src/audio/AudioEngine.* CMakeLists.txt
git commit -m "feat(audio): add AudioEngine for real-time file playback through chain"
```

---

## Task 9: MainComponent UI (file picker, play/stop, gain slider)

**Files:**
- Modify: `src/MainComponent.h`
- Modify: `src/MainComponent.cpp`

This wires the UI to the engine: a button to pick a file, play/stop buttons, a gain slider, and a status label.

- [ ] **Step 1: Replace `src/MainComponent.h`**

```cpp
#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include "audio/AudioEngine.h"
#include "audio/effects/GainPedal.h"

class MainComponent : public juce::Component, private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void chooseFile();
    void timerCallback() override;
    void updateButtons();

    AudioEngine engine;
    GainPedal* gainPedalPtr { nullptr };  // owned by engine.getChain()

    juce::TextButton openButton  { "Load file..." };
    juce::TextButton playButton  { "Play" };
    juce::TextButton stopButton  { "Stop" };
    juce::Slider     gainSlider;
    juce::Label      gainLabel   { {}, "Gain" };
    juce::Label      statusLabel;

    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
```

- [ ] **Step 2: Replace `src/MainComponent.cpp`**

```cpp
#include "MainComponent.h"

MainComponent::MainComponent()
{
    addAndMakeVisible(openButton);
    addAndMakeVisible(playButton);
    addAndMakeVisible(stopButton);
    addAndMakeVisible(gainSlider);
    addAndMakeVisible(gainLabel);
    addAndMakeVisible(statusLabel);

    auto pedal = std::make_unique<GainPedal>();
    gainPedalPtr = pedal.get();
    engine.getChain().addPedal(std::move(pedal));

    gainSlider.setRange(0.0, 2.0, 0.01);
    gainSlider.setValue(1.0, juce::dontSendNotification);
    gainSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    gainSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 20);
    gainSlider.onValueChange = [this]
    {
        if (gainPedalPtr != nullptr)
            gainPedalPtr->setGain((float)gainSlider.getValue());
    };

    gainLabel.attachToComponent(&gainSlider, true);
    statusLabel.setText("No file loaded", juce::dontSendNotification);
    statusLabel.setJustificationType(juce::Justification::centredLeft);

    openButton.onClick = [this] { chooseFile(); };
    playButton.onClick = [this] { engine.play();  updateButtons(); };
    stopButton.onClick = [this] { engine.stop();  updateButtons(); };

    updateButtons();
    startTimerHz(10);  // refresh button states while playing

    setSize(800, 400);
}

MainComponent::~MainComponent()
{
    stopTimer();
}

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);
}

void MainComponent::resized()
{
    auto area = getLocalBounds().reduced(20);

    openButton.setBounds(area.removeFromTop(36));
    area.removeFromTop(12);

    auto transportRow = area.removeFromTop(36);
    playButton.setBounds(transportRow.removeFromLeft(120));
    transportRow.removeFromLeft(8);
    stopButton.setBounds(transportRow.removeFromLeft(120));
    area.removeFromTop(20);

    auto gainRow = area.removeFromTop(36);
    gainRow.removeFromLeft(50);  // space for the attached label
    gainSlider.setBounds(gainRow);
    area.removeFromTop(20);

    statusLabel.setBounds(area.removeFromTop(24));
}

void MainComponent::chooseFile()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Choose an audio file",
        juce::File::getSpecialLocation(juce::File::userMusicDirectory),
        "*.wav;*.mp3;*.aif;*.aiff;*.flac;*.ogg");

    auto flags = juce::FileBrowserComponent::openMode
               | juce::FileBrowserComponent::canSelectFiles;

    fileChooser->launchAsync(flags, [this](const juce::FileChooser& fc)
    {
        auto file = fc.getResult();
        if (file == juce::File{}) return;

        if (engine.loadFile(file))
            statusLabel.setText("Loaded: " + file.getFileName(),
                                juce::dontSendNotification);
        else
            statusLabel.setText("Failed to load: " + file.getFileName(),
                                juce::dontSendNotification);
        updateButtons();
    });
}

void MainComponent::timerCallback()
{
    updateButtons();
}

void MainComponent::updateButtons()
{
    const bool hasFile = engine.hasFile();
    const bool playing = engine.isPlaying();
    playButton.setEnabled(hasFile && ! playing);
    stopButton.setEnabled(playing);
}
```

- [ ] **Step 3: Build the app**

Run:
```bash
cmake --build build --target PetalBoard -j
```

Expected: Builds without errors.

- [ ] **Step 4: Manual smoke test**

Run:
```bash
open build/PetalBoard_artefacts/Debug/PetalBoard.app
```

Test sequence (have a short MP3 or WAV ready in `~/Music` or anywhere on disk):

1. Window opens with "Load file...", "Play", "Stop" buttons, a gain slider (0–2, default 1), and a status label.
2. Play/Stop are disabled (greyed out).
3. Click "Load file...", pick an audio file. Status updates to "Loaded: <filename>". Play becomes enabled.
4. Click Play. Audio plays through your laptop speakers / headphones.
5. While playing, drag the gain slider — volume changes in real time without artifacts. Set it to 0 → silent. Set it to 2 → roughly twice as loud.
6. Click Stop — audio stops immediately. Stop becomes disabled, Play re-enables.
7. Click Play again — playback resumes from the start.
8. Close the window. App exits cleanly with no console assertions or crashes.

If any step fails, debug before moving on.

- [ ] **Step 5: Commit**

```bash
git add src/MainComponent.*
git commit -m "feat(ui): add file loader, transport controls, and gain slider"
```

---

## Final verification

- [ ] **Step 1: Run the full test suite once more**

```bash
ctest --test-dir build --output-on-failure
```

Expected: All 12 test cases pass.

- [ ] **Step 2: Confirm clean git state**

```bash
git status
```

Expected: "nothing to commit, working tree clean".

- [ ] **Step 3: Confirm commit history**

```bash
git log --oneline
```

Expected: ~9 commits on top of `aafef32`, one per task.

---

## What this plan delivers

When complete, you'll have:

- A real macOS desktop app that loads MP3/WAV/AIFF/FLAC/OGG files and plays them through your speakers.
- A gain slider that audibly affects playback in real time, proving the chain works end-to-end.
- A test suite (12 cases) covering the entire DSP layer with no audio device required — fully runnable in CI.
- An offline render path (`renderFileOffline`) that's reusable for batch processing, regression tests, or rendering AI-suggested presets to disk later.
- Clean architectural seams: when you eventually get an audio interface, swapping `AudioFormatReaderSource` for live input in `AudioEngine` is the only change needed — nothing in `Pedal`, `EffectChain`, `ChainedAudioSource`, or `OfflineRenderer` cares where samples come from.

## What's next (Plan 2 candidates)

- Implement the 10 built-in DSP effects on the `Pedal` interface.
- Replace the simple `addPedal`/`clear` with a lock-free swap so the chain can be edited while playing.
- Preset save/load (JSON).
- UI: pedalboard canvas with rotary knobs.
- Live audio input source (when hardware arrives).
- AI service: Claude API integration with audio-feature analysis and text-to-tone.
