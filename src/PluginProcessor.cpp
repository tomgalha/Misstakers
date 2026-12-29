#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout MidwestProcessor::layout()
{
    using F = juce::AudioParameterFloat; using C = juce::AudioParameterChoice;
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto knob = [&] (const char* id, const char* name, float def)
    {
        l.add (std::make_unique<F> (juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (0, 10, 0.01f), def,
               juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1); })));
    };
    knob ("brillo", "Compresor", 5); knob ("roto", "Distorsion", 2.5f); knob ("doble", "Segunda guitarra", 4); knob ("lejos", "Reverb y eco", 3);
    l.add (std::make_unique<F> (juce::ParameterID { "vol", 1 }, "Volumen", juce::NormalisableRange<float> (-24, 12, 0.1f), 0.0f,
           juce::AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction ([] (float v, int) { return (v > 0 ? "+" : "") + juce::String (v, 1); })));
    l.add (std::make_unique<C> (juce::ParameterID { "chorus", 1 }, "Chorus Juno", juce::StringArray { "Apagado", "I", "II", "I+II" }, 0));
    l.add (std::make_unique<C> (juce::ParameterID { "captura", 1 }, "Usar captura NAM", juce::StringArray { "No", "Si" }, 0));
    l.add (std::make_unique<C> (juce::ParameterID { "gabinete", 1 }, "Gabinete en la captura", juce::StringArray { "No", "Si" }, 1));
    knob ("cinta", "Cinta", 0);
    l.add (std::make_unique<C> (juce::ParameterID { "congelar", 1 }, "Congelar", juce::StringArray { "No", "Si" }, 0));
    return l;
}

MidwestProcessor::MidwestProcessor()
    : AudioProcessor (BusesProperties().withInput ("Guitarra", juce::AudioChannelSet::stereo(), true).withOutput ("Salida", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MidwestEmo", layout())
{
    auto r = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    brillo = r ("brillo"); roto = r ("roto"); doble = r ("doble"); lejos = r ("lejos"); vol = r ("vol"); cinta = r ("cinta"); congelar = r ("congelar"); choOn = r ("chorus"); namOn = r ("captura"); cabOn = r ("gabinete");
    setTuning (0); apvts.state.setProperty ("preset", factoryPresets()[0].name, nullptr);
}
MidwestProcessor::~MidwestProcessor() { pool.removeAllJobs (true, 60000); }

bool MidwestProcessor::isBusesLayoutSupported (const BusesLayout& b) const
{
    const auto in = b.getMainInputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo()) && b.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void MidwestProcessor::prepareToPlay (double rate, int)
{
    sr = rate;
    os.initProcessing (kChunk); os.reset();
    gate.prepare (sr); comp.prepare (sr); valve.prepare (sr, sr * 4); eq.prepare (sr); cab.prepare (sr); second.prepare (sr); chorus.prepare (sr); echo.prepare (sr); reverb.prepare (sr); tape.prepare (sr); freeze.prepare (sr); tuner.prepare (sr);
    curRig = -1; swap = 1;
    for (auto* s : { &sBrillo, &sRoto, &sNamIn, &sDoble, &sFb, &sEcho, &sRev, &sCinta, &sVol, &sMute }) s->init = false;
    // una captura depende de la frecuencia de muestreo: si cambio, se vuelve a cargar
    if (hostRate.exchange (rate) != rate) if (const auto f = namSlot().path; f.isNotEmpty()) loadNam (juce::File (f));
}

void MidwestProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buf.getNumSamples();
    if (buf.getNumChannels() < 2 || n == 0) return;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto b = pos->getBpm()) if (*b > 1) bpm = *b;
    float *L = buf.getWritePointer (0), *R = buf.getWritePointer (1);
    if (getMainBusNumInputChannels() == 1) buf.copyFrom (1, 0, buf, 0, 0, n);
    for (int i = 0; i < n; i += kChunk) processChunk (L + i, R + i, juce::jmin (kChunk, n - i));
}

void MidwestProcessor::processChunk (float* L, float* R, int n)
{
    const float k = 1.0f - std::exp (-(float) n / float (0.02 * sr));
    auto val = [] (std::atomic<float>* a) { return a->load (std::memory_order_relaxed); };
    sBrillo.next (val (brillo), k); sRoto.next (val (roto), k);
    const float br = sBrillo.v, ro = sRoto.v;

    // Brillo = compresor + agudos. La compuerta solo aparece cuando hay mucho Roto.
    comp.setAmount (br * 0.85f); const float gateAmt = juce::jmax (0.0f, (ro - 5.0f) * 0.7f); gate.setAmount (gateAmt);
    // con el pajaro despierto la guitarra no suena (salvo que el DAW este exportando)
    sMute.next (tunerOn.load (std::memory_order_relaxed) && ! isNonRealtime() ? 0.0f : 1.0f, k); float pk = 0;
    float x[kChunk]; const bool tuning = tunerOn.load (std::memory_order_relaxed);
    for (int i = 0; i < n; ++i)
    {
        float s = 0.5f * (L[i] + R[i]); if (! std::isfinite (s)) s = 0;
        if (tuning) tuner.push (s);
        pk = juce::jmax (pk, std::abs (s));
        x[i] = comp.process (gate.process (s * sMute.at (i, n), gateAmt));
    }
    if (pk > played.load (std::memory_order_relaxed)) played = pk;

    // Ampli: 0 = el de la casa, 1 = captura sola, 2 = captura + gabinete
    const int want = val (namOn) > 0.5f ? (val (cabOn) > 0.5f ? 2 : 1) : 0;
    if (curRig < 0) curRig = want;
    sNamIn.next (me::dbToLin ((ro - 2.5f) * 2.4f), k);
    if (curRig == 0)
    {
        valve.set (ro);
        float* ch[1] = { x }; juce::dsp::AudioBlock<float> block (ch, 1, (size_t) n);
        auto up = os.processSamplesUp (block);
        valve.processOs (up.getChannelPointer (0), (int) up.getNumSamples());
        os.processSamplesDown (block);
        for (int i = 0; i < n; ++i) x[i] = valve.midV (x[i]);
    }
    else
    {
        const juce::SpinLock::ScopedTryLockType tl (namLock);
        if (tl.isLocked() && namAmp != nullptr) { for (int i = 0; i < n; ++i) x[i] *= sNamIn.at (i, n); namAmp->process (x, n); }
    }
    eq.set (5.6f - br * 0.12f, 5.0f, 3.6f + br * 0.28f);
    for (int i = 0; i < n; ++i) { x[i] = eq (x[i]); if (curRig != 1) x[i] = cab (x[i]); }

    const bool changing = want != curRig;
    const float from = swap; swap = juce::jlimit (0.0f, 1.0f, swap + (changing ? -1.0f : 1.0f) * (float) n / float (0.008 * sr));
    if (from < 1 || swap < 1) for (int i = 0; i < n; ++i) x[i] *= from + (swap - from) * float (i + 1) / (float) n;
    if (changing && swap <= 0) curRig = want;

    // Lejos = eco en corcheas con puntillo + reverb, cada vez mas largos
    const float far = val (lejos) * 0.1f;
    sDoble.next (val (doble) * 0.1f, k); sFb.next (0.12f + 0.42f * far, k); sEcho.next (0.38f * std::pow (far, 1.4f), k); sRev.next (0.62f * std::pow (far, 1.3f), k);
    reverb.setSize (2.5f + 5.5f * far); sVol.next (me::dbToLin (val (vol) - 1.8f * far), k);
    const float ms = float (0.75 * 60000.0 / bpm); const int cho = juce::roundToInt (val (choOn)); // 0 apagado, 1 = I, 2 = II, 3 = I+II
    for (int i = 0; i < n; ++i)
    {
        float l, r;
        second.process (x[i], sDoble.at (i, n), l, r);
        chorus.process (l, r, cho, 0.9f);
        echo.process (l, r, ms, sFb.at (i, n), sEcho.at (i, n));
        reverb.process (l, r, sRev.at (i, n));
        L[i] = l; R[i] = r;
    }
    freeze.process (L, R, n, val (congelar) > 0.5f, isNonRealtime());
    // al final, todo a cinta: la guitarra, el eco y la reverb tiemblan juntos
    sCinta.next (val (cinta) * 0.1f, k); tape.process (L, R, n, val (cinta) > 0.05f ? sCinta.v : 0.0f);
    for (int i = 0; i < n; ++i) { const float g = sVol.at (i, n); L[i] *= g; R[i] *= g; }
}

void MidwestProcessor::setParam (const char* id, float v)
{
    auto* q = apvts.getParameter (id); q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture();
}

void MidwestProcessor::applyPreset (const Preset& pr)
{
    for (auto& [id, v] : pr.values) if (apvts.getParameter (id) != nullptr && id != "vol" && id != "congelar") setParam (id.toRawUTF8(), v);
    if (juce::File::isAbsolutePath (pr.nam) && pr.nam != namSlot().path) loadNam (juce::File (pr.nam));
    apvts.state.setProperty ("preset", pr.name, nullptr); sendChangeMessage();
}
Preset MidwestProcessor::currentAsPreset (const juce::String& name) const
{
    Preset p { name, {}, on ("captura") ? namSlot().path : juce::String(), true };
    for (auto* id : { "brillo", "roto", "doble", "lejos", "cinta", "chorus", "captura", "gabinete" }) p.values[id] = *apvts.getRawParameterValue (id);
    return p;
}

void MidwestProcessor::loadNam (const juce::File& f)
{
    { const juce::ScopedLock sl (slotLock); nam_ = { f.getFullPathName(), {}, true }; }
    sendChangeMessage();
    if (hostRate <= 0) return; // se carga cuando el DAW diga la frecuencia de muestreo
    const int gen = ++namGeneration; const double rate = hostRate;
    pool.addJob ([this, f, gen, rate]
    {
        if (gen != namGeneration) return;
        std::unique_ptr<me::NamAmp> fresh; juce::String err;
        if (! f.existsAsFile()) err = "no encuentro el archivo";
        else try { fresh = std::make_unique<me::NamAmp> (f, rate, kChunk); } catch (...) { err = "no pude leerla"; fresh.reset(); }
        if (gen != namGeneration) return;
        { const juce::SpinLock::ScopedLockType sl (namLock); std::swap (namAmp, fresh); }
        { const juce::ScopedLock sl (slotLock); nam_.error = err; nam_.loading = false; }
        sendChangeMessage();
    });
}
void MidwestProcessor::waitForLoads() { while (pool.getNumJobs() > 0) juce::Thread::sleep (5); }

void MidwestProcessor::getStateInformation (juce::MemoryBlock& mb)
{
    auto st = apvts.copyState(); st.setProperty ("nam", namSlot().path, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, mb);
}
void MidwestProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    const auto n = apvts.state.getProperty ("nam").toString();
    if (juce::File::isAbsolutePath (n) && n != namSlot().path) loadNam (juce::File (n));
    sendChangeMessage();
}
juce::AudioProcessorEditor* MidwestProcessor::createEditor() { return new MidwestEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MidwestProcessor(); }
