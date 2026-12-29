#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace ui
{
struct Look : juce::LookAndFeel_V4
{
    Look();
    juce::Typeface::Ptr hand, clear; // titulos / notas y textos chicos
    juce::Font small (float h) const { return juce::Font (clear).withHeight (h); }
    juce::Font font (float h) const { return juce::Font (hand).withHeight (h); }
    juce::Font getPopupMenuFont() override { return small (20); }
    void drawPopupMenuBackground (juce::Graphics& g, int, int) override { g.fillAll (juce::Colours::white); }
};

// Un disco de papel con una bolita que gira
class Knob : public juce::Slider
{
public:
    Knob (MidwestProcessor&, const juce::String& id, const juce::String& label, const juce::String& what, Look&, const juce::String& tip);
    void paint (juce::Graphics&) override;
    void spin (float a) { angle = a; repaint(); }
    juce::Image reel; // solo la de Cinta: un carretel que gira
    void mouseEnter (const juce::MouseEvent& e) override { Slider::mouseEnter (e); repaint(); }
    void mouseExit (const juce::MouseEvent& e) override { Slider::mouseExit (e); repaint(); }
private:
    Look& look; juce::String label, what; juce::Image ball; float angle = 0; juce::SliderParameterAttachment att;
};

struct Hot : juce::Button // zona clickeable sin dibujo propio
{
    explicit Hot (const juce::String& n) : juce::Button (n) { setMouseCursor (juce::MouseCursor::PointingHandCursor); setWantsKeyboardFocus (false); setMouseClickGrabsKeyboardFocus (false); } // el teclado es del DAW: la barra espaciadora tiene que dar play
    void paintButton (juce::Graphics&, bool, bool) override {}
};

class Table : public juce::Component, private juce::Timer
{
public:
    Table (MidwestProcessor&, Look&);
    void paint (juce::Graphics&) override;
    void refresh();
private:
    void timerCallback() override;
    void toggleTuner();
    void ampMenu(); void presetMenu(); void askName(); void loadCurrent(); void tuningMenu(); void chooseNam();
    static float branchY (float x);

    MidwestProcessor& proc; Look& look;
    juce::Image dia_, noche_; float bgScale = 0; // los fondos ya escalados al tamano real de la ventana
    juce::Image fondo, noche, nido, gota, sol, luna, columpio, etiqueta; std::array<juce::Image, 3> pajaro, canta, duerme, nube, llueve;
    Knob brillo, roto, doble, lejos, cinta, vol; std::array<juce::Image, 4> boton; Hot cho1 { "Chorus I" }, cho2 { "Chorus II" }, cloud { "Chorus" }, amp { "Ampli" }, bird { "Afinador" }, sun { "Congelar" }, tag { "Presets" }, tuning { u8 ("Afinaci\xc3\xb3n") };
    std::unique_ptr<juce::FileChooser> chooser;

    int active = -1, silent = 1000, histN = 0, tick = 0, frame = 0; double cents = 0, shown = 0; std::array<double, 5> hist {};
    float birdX = 420, hop = 0; bool birdLeft = true; int raining = 0; float rain = 0, turn = 0, night = 0;
    struct Swing { float x, hz, angle, vel; }; std::array<Swing, 2> swings { { { 588, 0.52f, 0, 0 }, { 634, 0.58f, 0.12f, 0 } } }; float lastPeak = 0; bool swinging = false, birdMoved = false; int lastFreeze = 0;
    Preset current; bool touched = false; juce::TextEditor nameBox;
};
} // namespace ui

class MidwestEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::ChangeListener
{
public:
    explicit MidwestEditor (MidwestProcessor&);
    ~MidwestEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::white); }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { return f.size() == 1 && f[0].endsWithIgnoreCase (".nam"); }
    void filesDropped (const juce::StringArray&, int, int) override;
    static constexpr int W = 760, H = 530;
private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override { table.refresh(); }
    MidwestProcessor& proc; ui::Look look; ui::Table table; juce::TooltipWindow tips { this, 600 };
};
