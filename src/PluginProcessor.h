#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Dsp.h"
#include "Freeze.h"
#include "Presets.h"
#include "NamAmp.h"
#include "Tuner.h"

inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

class MidwestProcessor : public juce::AudioProcessor, public juce::ChangeBroadcaster
{
public:
    MidwestProcessor();
    ~MidwestProcessor() override;

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Misstakers"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 7.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void loadNam (const juce::File&);
    void waitForLoads(); // para las pruebas
    struct FileSlot { juce::String path, error; bool loading = false; };
    FileSlot namSlot() const { const juce::ScopedLock sl (slotLock); return nam_; }
    bool on (const char* id) const { return *apvts.getRawParameterValue (id) > 0.5f; }
    int chorusMode() const { return juce::roundToInt (apvts.getRawParameterValue ("chorus")->load()); }
    void setParam (const char* id, float v);

    int getTuning() const { return juce::jlimit (0, (int) me::tunings().size() - 1, (int) apvts.state.getProperty ("tuning", 0)); }
    void setTuning (int i) { apvts.state.setProperty ("tuning", i, nullptr); }

    void applyPreset (const Preset&);
    Preset currentAsPreset (const juce::String& name) const; // lo que suena ahora, para guardarlo

    juce::AudioProcessorValueTreeState apvts;
    me::Freeze freeze;
    std::atomic<float> played { 0 }; // pico de lo que se toco desde la ultima mirada: mueve las hamacas
    me::Tuner tuner;
    std::atomic<bool> tunerOn { false }; // arranca apagado y no se guarda con el proyecto

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void processChunk (float* L, float* R, int n);

    std::atomic<float> *brillo, *roto, *doble, *lejos, *cinta, *congelar, *vol, *choOn, *namOn, *cabOn;
    static constexpr int kChunk = 64;
    juce::dsp::Oversampling<float> os { 1, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, false };
    me::Gate gate; me::Compressor comp; me::ValveAmp valve; me::ToneEq eq; me::Cab cab; me::SecondGuitar second; me::JunoChorus chorus; me::Echo echo; me::Reverb reverb; me::Tape tape;
    std::unique_ptr<me::NamAmp> namAmp; juce::SpinLock namLock;

    double sr = 48000, bpm = 120; std::atomic<double> hostRate { 0 };
    int curRig = -1; float swap = 1; // fundido corto al cambiar de ampli
    struct Smooth { float v = 0, prev = 0; bool init = false; void next (float t, float k) { prev = v; v = init ? v + k * (t - v) : t; if (! init) prev = v; init = true; }
                    float at (int i, int n) const { return prev + (v - prev) * float (i + 1) / float (n); } };
    Smooth sBrillo, sRoto, sNamIn, sDoble, sFb, sEcho, sRev, sCinta, sVol, sMute;

    mutable juce::CriticalSection slotLock; FileSlot nam_; std::atomic<int> namGeneration { 0 };
    juce::ThreadPool pool { 1 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MidwestProcessor)
};
