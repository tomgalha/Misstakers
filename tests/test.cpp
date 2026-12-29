// Pruebas de sonido: genera una guitarra sintetica (Karplus-Strong), la pasa por el plugin y mide.
#include "../src/PluginProcessor.h"
#include "../src/PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <iostream>
using Buf = juce::AudioBuffer<float>;

static Buf pluck (double sr, std::vector<std::pair<double, double>> notes, double len, float amp = 0.10f) // (inicio s, Hz)
{
    Buf b (2, int (sr * len)); b.clear(); juce::Random rnd (7);
    for (auto [t0, hz] : notes)
    {
        const double per = sr / hz - 0.5; const int n = (int) per; const float fr = float (per - n); std::vector<float> d ((size_t) n + 2, 0.0f);
        float lp = 0; for (auto& v : d) { const float w = rnd.nextFloat() * 2 - 1; lp += 0.35f * (w - lp); v = lp; } // pua blanda
        size_t i = 0; float prev = 0, tot = 0;
        std::vector<float> ring (d); const int size = (int) ring.size();
        for (int s = 0; s < b.getNumSamples() - int (t0 * sr); ++s)
        {
            const float y0 = ring[(size_t) ((s + size - n) % size)], y1 = ring[(size_t) ((s + size - n - 1) % size)];
            const float y = y0 + fr * (y1 - y0), f = 0.4985f * (y + prev); prev = y; ring[(size_t) (s % size)] = f;
            b.addSample (0, int (t0 * sr) + s, f * amp * 3); juce::ignoreUnused (i, tot);
        }
    }
    b.copyFrom (1, 0, b, 0, 0, b.getNumSamples()); return b;
}
static void set (MidwestProcessor& p, const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static double run (MidwestProcessor& p, Buf& b, int block)
{
    juce::MidiBuffer m; const auto t = juce::Time::getMillisecondCounterHiRes();
    for (int i = 0; i < b.getNumSamples(); i += block) { const int n = std::min (block, b.getNumSamples() - i); float* c[2] = { b.getWritePointer (0, i), b.getWritePointer (1, i) }; Buf v (c, 2, n); p.processBlock (v, m); }
    return (juce::Time::getMillisecondCounterHiRes() - t) / 1000.0;
}
static double db (double x) { return 20 * std::log10 (x + 1e-12); }
static bool finite (const Buf& b) { for (int c = 0; c < 2; ++c) for (int i = 0; i < b.getNumSamples(); ++i) if (! std::isfinite (b.getSample (c, i))) return false; return true; }
static void wav (const Buf& b, double sr, const juce::File& f)
{
    f.deleteFile(); juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (new juce::FileOutputStream (f), sr, 2, 24, {}, 0)); wr->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}
static int fails = 0;
static void check (bool ok, const juce::String& s) { std::cout << (ok ? "  ok   " : "  FALLA ") << s << std::endl; fails += ! ok; }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "salida"); out.createDirectory();
    const juce::File models (argc > 2 ? juce::String (argv[2]) : juce::String());
    auto hz = [] (int m) { return me::noteHz (m); };

    std::cout << "== Afinador" << std::endl;
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        double worst = 0; int miss = 0;
        for (auto& t : me::tunings()) for (int n : t.notes) for (double off : { -30.0, -4.0, 0.0, 7.0 })
        {
            auto tu = std::make_unique<me::Tuner>(); tu->prepare (sr); const double f = hz (n) * std::pow (2.0, off / 1200);
            // cuerda con armonicos y ruido
            juce::Random r (n); for (int i = 0; i < int (sr * 0.5); ++i) { double s = 0; for (int h = 1; h < 9; ++h) s += std::sin (2 * 3.141592653589793 * f * h * i / sr + h) / h * (h == 1 ? 0.5 : 1); tu->push (float (0.05 * s + 0.001 * (r.nextDouble() - 0.5))); }
            const double d = tu->detect(); if (d <= 0 || std::abs (1200 * std::log2 (d / f)) > 50) ++miss; else worst = std::max (worst, std::abs (1200 * std::log2 (d / f)));
        }
        check (miss == 0 && worst < 1.0, "sr " + juce::String (sr) + ": error maximo " + juce::String (worst, 2) + " cents, notas erradas " + juce::String (miss));
    }

    // arpegio original en FACGCE
    const double T = 0.15; std::vector<std::pair<double, double>> riff; const int seq[] = { 41, 60, 64, 55, 67, 64, 60, 48, 64, 69, 67, 60, 45, 64, 60, 55, 72, 67, 64, 57, 43, 62, 67, 59, 64, 62, 57, 53, 60, 64, 67, 72 };
    for (int rep = 0; rep < 2; ++rep) for (int i = 0; i < 32; ++i) riff.push_back ({ (rep * 32 + i) * T, hz (seq[i]) });
    std::cout << "== Niveles" << std::endl;
    for (double sr : { 48000.0, 44100.0 })
    {
        auto dry = pluck (sr, riff, 12.5); if (sr == 48000.0) wav (dry, sr, out.getChildFile ("00 guitarra directa.wav"));
        std::cout << "  entrada: pico " << db (dry.getMagnitude (0, dry.getNumSamples())) << " rms " << db (dry.getRMSLevel (0, 0, dry.getNumSamples())) << std::endl;
        struct Demo { const char* name; float br, ro, dob, lej, cho; }; int i = 0;
        for (auto d : { Demo { "inicial", 5, 2.5f, 4, 3, 0 }, { "limpio seco", 3, 0, 0, 0, 0 }, { "tapping", 9, 3.5f, 5, 2.5f, 0 }, { "nostalgico con chorus", 6, 2, 5, 7, 1 }, { "roto", 4, 8, 9, 2, 0 }, { "chorus II", 6, 2, 5, 3, 2 }, { "chorus I+II", 6, 2, 5, 3, 3 }, { "todo a 10", 10, 10, 10, 10, 3 } })
        {
            MidwestProcessor p; p.setPlayConfigDetails (2, 2, sr, 512); p.prepareToPlay (sr, 512); set (p, "brillo", d.br); set (p, "roto", d.ro); set (p, "doble", d.dob); set (p, "lejos", d.lej); set (p, "chorus", d.cho); auto b = dry; const double t = run (p, b, 512);
            const double pk = db (b.getMagnitude (0, b.getNumSamples())), rm = db (b.getRMSLevel (0, 0, b.getNumSamples()));
            check (finite (b) && pk < 0 && rm > -32 && rm < -11, juce::String (d.name) + ": pico " + juce::String (pk, 1) + " rms " + juce::String (rm, 1) + " cpu " + juce::String (100 * t / 12.5, 1) + "%");
            if (sr == 48000.0) wav (b, sr, out.getChildFile (juce::String (++i).paddedLeft ('0', 2) + " " + d.name + ".wav"));
        }
        { juce::String s = "rms segun roto:"; for (float g : { 0.f, 2.f, 4.f, 6.f, 8.f, 10.f }) { MidwestProcessor p; p.prepareToPlay (sr, 512); set (p, "lejos", 0); set (p, "roto", g); auto b = dry; run (p, b, 512); s << " " << juce::String (db (b.getRMSLevel (0, 0, b.getNumSamples())), 1); } std::cout << "  " << s << std::endl; }
    }

    std::cout << "== Cinta" << std::endl;
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        auto dry = pluck (sr, riff, 12.5); juce::String lv = "rms segun cinta @" + juce::String (sr) + ":"; double lo = 0, hi = -99;
        for (float c : { 0.f, 0.5f, 2.f, 4.f, 6.f, 8.f, 10.f }) { MidwestProcessor p; p.prepareToPlay (sr, 512); set (p, "cinta", c); auto b = dry; const double t = run (p, b, 512); const double r = db (b.getRMSLevel (0, 0, b.getNumSamples())); lv << " " << juce::String (r, 1); lo = std::min (lo, r); hi = std::max (hi, r); if (! finite (b)) hi = 99; if (c == 10) lv << "  cpu " << juce::String (100 * t / 12.5, 1) << "%";
            if (sr == 48000.0 && (c == 4 || c == 8)) wav (b, sr, out.getChildFile ("09 cinta " + juce::String ((int) c) + ".wav")); }
        check (hi - lo < 4, lv);
    }
    {
        me::Tape t; t.prepare (48000); // cuanto tiembla la afinacion de un La 220
        for (float am : { 0.2f, 0.4f, 0.7f, 1.0f })
        {
            t.prepare (48000); std::vector<float> y; double ph = 0; for (int b = 0; b < 15000; ++b) { float l[64], r[64]; for (int i = 0; i < 64; ++i) { ph += 220 / 48000.0; l[i] = r[i] = 0.2f * (float) std::sin (6.283185307 * ph); } t.process (l, r, 64, am); y.insert (y.end(), l, l + 64); }
            std::vector<double> z; for (size_t i = 96000; i < y.size(); ++i) if (y[i - 1] < 0 && y[i] >= 0) z.push_back ((double) i - y[i] / (y[i] - y[i - 1]));
            double s2 = 0, mx = 0; int n = 0; for (size_t i = 8; i < z.size(); i += 4) { const double c = 1200 * std::log2 (8 * 48000.0 / (z[i] - z[i - 8]) / 220); s2 += c * c; mx = std::max (mx, std::abs (c)); ++n; }
            const double e = std::sqrt (s2 / n); check (mx < 45 && e > 1, "temblor con cinta " + juce::String (am * 10, 0) + ": tipico " + juce::String (e, 1) + " cents, maximo " + juce::String (mx, 1));
        }
        MidwestProcessor p; p.prepareToPlay (48000, 512); MidwestProcessor q; q.prepareToPlay (48000, 512); set (q, "cinta", 8); auto a = pluck (48000, riff, 3), b = a; Buf w (2, 24000); w.clear(); auto w2 = w; run (q, w, 512); set (q, "cinta", 0); run (q, w2, 512); run (q, b, 512); run (p, a, 512);
        check (std::abs (db (a.getRMSLevel (0, 0, 96000)) - db (b.getRMSLevel (0, 0, 96000))) < 0.5, "al volver a 0 queda como si no estuviera");
    }

    std::cout << "== Presets" << std::endl;
    {
        auto dry = pluck (48000, riff, 9);
        for (auto& pr : factoryPresets()) { MidwestProcessor p; p.prepareToPlay (48000, 512); p.applyPreset (pr); auto b = dry; run (p, b, 512); const double r = db (b.getRMSLevel (0, 0, b.getNumSamples())); check (finite (b) && r > -27 && r < -17 && b.getMagnitude (0, b.getNumSamples()) < 1, pr.name + ": rms " + juce::String (r, 1)); }
        MidwestProcessor p; set (p, "roto", 6.5f); set (p, "cinta", 3); const auto nom = u8 ("prueba autom\xc3\xa1tica: \xc3\xb1/1"); const bool sv = savePreset (p.currentAsPreset (nom)); bool found = false; MidwestProcessor q;
        for (auto& u : userPresets()) if (u.name == nom) { found = true; q.applyPreset (u); }
        check (sv && found && std::abs (*q.apvts.getRawParameterValue ("roto") - 6.5f) < 0.02f && std::abs (*q.apvts.getRawParameterValue ("cinta") - 3) < 0.02f, "guardar y volver a cargar uno propio"); presetFile (nom).deleteFile(); check (! presetFile (nom).existsAsFile(), "borrarlo");
    }
    std::cout << "== Congelar" << std::endl;
    for (double sr : { 44100.0, 48000.0, 96000.0 }) for (bool rt : { false, true })
    {
        MidwestProcessor p; p.setNonRealtime (! rt); p.prepareToPlay (sr, 256); set (p, "lejos", 0); auto b = pluck (sr, { { 0, 220 }, { 0.15, 277.18 }, { 0.3, 329.63 }, { 0.8, 440 } }, 1.6); const double t0 = db (b.getRMSLevel (0, 0, b.getNumSamples())); run (p, b, 256); set (p, "congelar", 1);
        Buf z (2, int (sr * 0.02)); double slow = 0; auto quiet = [&] (double s) { double e = 0; int n = 0; float pk = 0, step = 0, last = 0; bool f = true; for (int k = 0; k < int (s / 0.02); ++k) { z.clear(); slow = std::max (slow, run (p, z, 256)); if (rt && k < 60) juce::Thread::sleep (3); e += std::pow (z.getRMSLevel (0, 0, z.getNumSamples()), 2); ++n; pk = std::max (pk, z.getMagnitude (0, z.getNumSamples())); for (int i = 0; i < z.getNumSamples(); ++i) { if (! f) step = std::max (step, std::abs (z.getSample (0, i) - last)); last = z.getSample (0, i); f = false; } } juce::ignoreUnused (step); return std::pair (db (std::sqrt (e / n)), (double) pk); };
        quiet (2); const auto a1 = quiet (4); quiet (40); const auto a2 = quiet (4); set (p, "congelar", 0); quiet (2.5); const auto a3 = quiet (1);
        check (a1.first > -45 && std::abs (a1.first - a2.first) < 2.5 && a1.second < 0.9 && a3.first < -90, juce::String (rt ? "en vivo @" : "exportando @") + juce::String (sr) + ": colchon " + juce::String (a1.first, 1) + " dB, a los 46 s " + juce::String (a2.first, 1) + ", al soltar " + juce::String (a3.first, 1) + ", bloque mas lento " + juce::String (1000 * slow / (0.02 * sr / 256), 2) + " ms");
        juce::ignoreUnused (t0);
    }
    {
        MidwestProcessor p; p.setNonRealtime (true); p.prepareToPlay (48000, 256); set (p, "congelar", 1); Buf z (2, 48000); z.clear(); run (p, z, 256); check (p.freeze.state == 1 && z.getMagnitude (0, 48000) < 1e-4f, "en silencio espera"); auto b = pluck (48000, riff, 3); run (p, b, 256); check (p.freeze.state == 2, "y congela cuando empezas a tocar");
        MidwestProcessor q; q.prepareToPlay (48000, 256); q.setNonRealtime (true); auto c = pluck (48000, riff, 6); run (q, c, 256); set (q, "congelar", 1); Buf w (2, 48000 * 6); w.clear(); run (q, w, 256); Buf all (2, 48000 * 12); for (int ch = 0; ch < 2; ++ch) { all.copyFrom (ch, 0, c, ch, 0, 48000 * 6); all.copyFrom (ch, 48000 * 6, w, ch, 0, 48000 * 6); } wav (all, 48000, out.getChildFile ("10 congelar.wav"));
    }
    std::cout << "== Afinar en silencio" << std::endl;
    { MidwestProcessor p; p.prepareToPlay (48000, 512); p.tunerOn = true; auto b = pluck (48000, { { 0, 220 } }, 3); run (p, b, 512); check (b.getRMSLevel (0, 48000, 96000) < 1e-3f && std::abs (1200 * std::log2 (p.tuner.detect() / 220)) < 20, "despierto: escucha pero no suena"); p.tunerOn = false; auto c = pluck (48000, riff, 3); run (p, c, 512); check (c.getRMSLevel (0, 48000, 96000) > 0.02f, "dormido: suena"); p.setNonRealtime (true); p.tunerOn = true; auto d = pluck (48000, riff, 3); run (p, d, 512); check (d.getRMSLevel (0, 48000, 96000) > 0.02f, "exportando nunca se calla"); }

    std::cout << "== Capturas NAM" << std::endl;
    if (models.isDirectory()) for (auto name : { "wavenet.nam", "wavenet_a1_standard.nam", "lstm.nam", "A2.nam" }) for (double sr : { 48000.0, 44100.0, 96000.0 })
    {
        auto dry = pluck (sr, riff, 6); MidwestProcessor p; p.prepareToPlay (sr, 512); set (p, "captura", 1); set (p, "lejos", 0); p.loadNam (models.getChildFile (name)); p.waitForLoads();
        const double t = run (p, dry, 480); const double rm = db (dry.getRMSLevel (0, 0, dry.getNumSamples()));
        check (p.namSlot().error.isEmpty() && finite (dry) && rm > -60, juce::String (name) + " @" + juce::String (sr) + ": rms " + juce::String (rm, 1) + " cpu " + juce::String (100 * t / 6, 1) + "%");
    }
    { MidwestProcessor p; p.prepareToPlay (48000, 512); auto bad = out.getChildFile ("roto.nam"); bad.replaceWithText ("{ hola"); p.loadNam (bad); p.waitForLoads(); check (p.namSlot().error.isNotEmpty(), "un archivo roto avisa y no cuelga"); bad.deleteFile(); }

    std::cout << "== Estado y bloques raros" << std::endl;
    {
        MidwestProcessor p; p.prepareToPlay (48000, 512); p.setTuning (4); set (p, "chorus", 2); set (p, "roto", 7); juce::MemoryBlock mb; p.getStateInformation (mb); MidwestProcessor q; q.prepareToPlay (48000, 512); q.setStateInformation (mb.getData(), (int) mb.getSize());
        check (q.getTuning() == 4 && q.chorusMode() == 2 && std::abs (*q.apvts.getRawParameterValue ("roto") - 7) < 0.02f, "el estado se guarda y vuelve");
        juce::Random rr (9); Buf b = pluck (48000, riff, 6); juce::MidiBuffer m; bool ok = true; double maxStep = 0; float last = 0;
        for (int i = 0; i < b.getNumSamples();) { const int n = std::min (1 + rr.nextInt (1500), b.getNumSamples() - i); if (rr.nextInt (4) == 0) for (auto* prm : p.getParameters()) if (prm->getName (20) != "Volumen") prm->setValueNotifyingHost (rr.nextFloat()); float* c[2] = { b.getWritePointer (0, i), b.getWritePointer (1, i) }; Buf v (c, 2, n); p.processBlock (v, m); i += n; }
        for (int i = 0; i < b.getNumSamples(); ++i) { maxStep = std::max (maxStep, (double) std::abs (b.getSample (0, i) - last)); last = b.getSample (0, i); }
        ok = finite (b) && b.getMagnitude (0, b.getNumSamples()) < 8; check (ok, "parametros al azar: pico " + juce::String (b.getMagnitude (0, b.getNumSamples()), 2));
        MidwestProcessor s; s.prepareToPlay (48000, 512); set (s, "lejos", 10); auto one = pluck (48000, { { 0, 220 } }, 1); Buf lng (2, 48000 * 60); lng.clear(); lng.copyFrom (0, 0, one, 0, 0, 48000); lng.copyFrom (1, 0, one, 1, 0, 48000); run (s, lng, 512);
        check (lng.getRMSLevel (0, 48000 * 55, 48000 * 5) < lng.getRMSLevel (0, 0, 48000) * 0.1f, "delay y reverb al maximo se apagan solos: " + juce::String (db (lng.getRMSLevel (0, 48000 * 55, 48000 * 5)), 1) + " dB a los 55 s");
    }

    std::cout << "== Ventana" << std::endl;
    {
        MidwestProcessor p; p.prepareToPlay (48000, 512); std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        auto shot = [&] (const char* n) { auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.5f); auto f = out.getChildFile (n); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o); };
        juce::MessageManager::getInstance()->runDispatchLoopUntil (300); shot ("ui-quieto.png");
        auto play = [&] (double f, int frames) { double ph = 0; juce::MidiBuffer m; for (int k = 0; k < frames; ++k) { Buf b (2, 1600); for (int i = 0; i < 1600; ++i) { ph += f / 48000; const float s = float (0.1 * (std::sin (6.283185307 * ph) + 0.5 * std::sin (12.56637 * ph))); b.setSample (0, i, s); b.setSample (1, i, s); } p.processBlock (b, m); juce::MessageManager::getInstance()->runDispatchLoopUntil (33); } };
        play (me::noteHz (48), 20); shot ("ui-apagado.png"); check (! p.tunerOn && p.tuner.detect() == 0.0, "el afinador arranca apagado y no escucha");
        p.tunerOn = true; play (me::noteHz (48), 20); check (std::abs (1200 * std::log2 (p.tuner.detect() / me::noteHz (48))) < 1, "prendido, escucha la nota");
        for (auto* c : ed->getChildren()) for (auto* k : c->getChildren()) if (k->getName() == "Afinador") { auto* b = dynamic_cast<juce::Button*> (k); b->onClick(); check (! p.tunerOn && p.tuner.detect() == 0.0, "tocar el pajaro lo apaga"); b->onClick(); check (p.tunerOn, "tocarlo de nuevo lo prende"); }
        play (me::noteHz (48) * std::pow (2.0, -28 / 1200.0), 45); shot ("ui-bajo.png"); set (p, "cinta", 5); set (p, "chorus", 1); set (p, "lejos", 8); set (p, "roto", 6); set (p, "captura", 1); p.loadNam (models.getChildFile ("wavenet.nam")); p.waitForLoads(); play (me::noteHz (60) * 1.0003, 60); shot ("ui-afinada.png"); p.tunerOn = false; set (p, "captura", 0); p.applyPreset (factoryPresets()[7]); set (p, "congelar", 1); play (220, 70); shot ("ui-noche.png");
        check (true, "capturas de pantalla");
    }
    std::cout << (fails ? "HAY FALLAS: " : "Todo bien. Fallas: ") << fails << std::endl; return fails;
}
