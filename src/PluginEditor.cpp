#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
const juce::Colour kTinta (0xff4b3f3b), kSuave (0xff8a7d77), kVerde (0xff3f5a24), kCrema (0xfffbf0d8), kRojo (0xffb0503a);
juce::Image img (const juce::String& name) { int n = 0; const auto* d = BinaryData::getNamedResource ((name + "_png").toRawUTF8(), n); return juce::ImageCache::getFromMemory (d, n); }
void put (juce::Graphics& g, const juce::Image& i, float x, float y, float alpha = 1) { g.setOpacity (alpha); g.drawImageTransformed (i, juce::AffineTransform::scale (0.5f).translated (x, y)); }
}

namespace ui
{
Look::Look()
{
    hand = juce::Typeface::createSystemTypefaceFor (BinaryData::Fredoka600_ttf, BinaryData::Fredoka600_ttfSize);
    clear = juce::Typeface::createSystemTypefaceFor (BinaryData::Fredoka400_ttf, BinaryData::Fredoka400_ttfSize);
    setDefaultSansSerifTypeface (clear);
    setColour (juce::PopupMenu::textColourId, kTinta); setColour (juce::PopupMenu::backgroundColourId, juce::Colours::white);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xffecd9ae)); setColour (juce::PopupMenu::highlightedTextColourId, kTinta);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xfff6eedf)); setColour (juce::TooltipWindow::textColourId, kTinta); setColour (juce::TooltipWindow::outlineColourId, juce::Colour (0xffd8cbb5));
}

//============================================================================== Perilla (104 x 142)
Knob::Knob (MidwestProcessor& p, const juce::String& id, const juce::String& l, const juce::String& w, Look& lk, const juce::String& tip) : look (lk), label (l), what (w), ball (img ("bolita")), att (*p.apvts.getParameter (id), *this)
{
    setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0); setTitle (l); setTooltip (tip); setWantsKeyboardFocus (false); setMouseClickGrabsKeyboardFocus (false); setMouseDragSensitivity (180);
    auto* q = p.apvts.getParameter (id); setDoubleClickReturnValue (true, q->convertFrom0to1 (q->getDefaultValue()));
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}
void Knob::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    const float a = (-135.0f + 270.0f * (float) valueToProportionOfLength (getValue())) * me::kPi / 180;
    const auto c = juce::Point<float> (52, 50).getPointOnCircumference (23, a);
    if (reel.isValid()) { g.setOpacity (1); g.drawImageTransformed (reel, juce::AffineTransform::translation (-44, -44).scaled (0.5f).rotated (angle).translated (52, 50)); }
    put (g, ball, c.x - 22, c.y - 22); g.setOpacity (1);
    const bool hot = isMouseOverOrDragging();
    g.setColour (hot ? kRojo : kTinta); g.setFont (look.font (20.5f));
    g.drawFittedText (hot ? getTextFromValue (getValue()) : label, 0, 96, 104, 26, juce::Justification::centred, 1, 0.8f);
    g.setColour (kSuave); g.setFont (look.small (15.5f)); g.drawFittedText (what, 0, 119, 104, 20, juce::Justification::centred, 1, 0.8f);
}

//============================================================================== La mesa
Table::Table (MidwestProcessor& p, Look& l) : proc (p), look (l), fondo (img ("fondo")), noche (img ("noche")), nido (img ("nido")), gota (img ("gota")), sol (img ("sol")), luna (img ("luna")), columpio (img ("columpio")), etiqueta (img ("etiqueta")),
    brillo (p, "brillo", "Compresor", "empareja notas", l, "Alto = para tapping."), roto (p, "roto", u8 ("Distorsi\xc3\xb3n"), "de limpio a roto", l, u8 ("Cu\xc3\xa1nto satura el ampli.")),
    doble (p, "doble", u8 ("2\xc2\xaa guitarra"), "en stereo", l, "Una segunda guitarra del lado derecho."), lejos (p, "lejos", "Reverb + eco", "de cerca a lejos", l, "El eco sigue el tempo del tema."), cinta (p, "cinta", "Cinta", "cassette gastado", l, u8 ("Satura suave, come agudos y hace temblar la afinaci\xc3\xb3n. En 0 est\xc3\xa1 apagada.")), vol (p, "vol", "Volumen", "salida", l, "Volumen de salida.")
{
    for (int i = 0; i < 3; ++i) { const juce::String n (i); pajaro[(size_t) i] = img ("pajaro" + n); canta[(size_t) i] = img ("canta" + n); duerme[(size_t) i] = img ("duerme" + n); nube[(size_t) i] = img ("nube" + n); llueve[(size_t) i] = img ("llueve" + n); }
    Knob* ks[] = { &brillo, &roto, &doble, &lejos, &cinta, &vol }; const int xs[] = { 74, 176, 278, 380, 482, 688 };
    for (int i = 0; i < 6; ++i) { addAndMakeVisible (ks[i]); ks[i]->setBounds (xs[i] - 52, 382, 104, 142); }
    cinta.reel = img ("carrete");
    int bi = 0; for (auto* n : { "boton1no", "boton1si", "boton2no", "boton2si" }) boton[(size_t) bi++] = img (n);
    // como en el Juno: I, II, o los dos apretados a la vez
    addAndMakeVisible (cho1); cho1.setBounds (540, 396, 44, 64); cho1.setTooltip ("Lento y ancho."); cho1.onClick = [this] { proc.setParam ("chorus", (float) (proc.chorusMode() ^ 1)); repaint(); };
    addAndMakeVisible (cho2); cho2.setBounds (586, 396, 44, 64); cho2.setTooltip (u8 ("M\xc3\xa1s movido. I y II juntos: vibrato r\xc3\xa1pido.")); cho2.onClick = [this] { proc.setParam ("chorus", (float) (proc.chorusMode() ^ 2)); repaint(); };
    addAndMakeVisible (cloud); cloud.setBounds (562, 84, 136, 80); cloud.setTooltip ("Si llueve, el chorus suena."); cloud.onClick = [this] { proc.setParam ("chorus", proc.chorusMode() ? 0.0f : 1.0f); repaint(); };
    addAndMakeVisible (amp); amp.setBounds (430, 270, 90, 94); amp.setTooltip (u8 ("Toc\xc3\xa1 para cargar tu ampli (.nam de TONE3000).")); amp.onClick = [this] { ampMenu(); };
    addAndMakeVisible (bird); bird.setBounds (160, 100, 330, 146); bird.setTooltip (u8 ("Toc\xc3\xa1 para prender o apagar el afinador. Prendido, la guitarra no suena.")); bird.onClick = [this] { toggleTuner(); };
    if (! proc.tunerOn) birdX = 300;
    addAndMakeVisible (sun); sun.setBounds (424, 84, 76, 54); sun.setTooltip (u8 ("Congela lo \xc3\xbaltimo que tocaste y lo deja sonando. De nuevo para soltarlo.")); sun.onClick = [this] { proc.setParam ("congelar", proc.on ("congelar") ? 0.0f : 1.0f); repaint(); };
    addAndMakeVisible (tag); tag.setBounds (568, 22, 172, 34); tag.setTooltip ("Presets"); tag.onClick = [this] { nameBox.setVisible (false); presetMenu(); };
    addChildComponent (nameBox); nameBox.setBounds (576, 25, 152, 27); nameBox.setFont (look.small (17)); nameBox.setJustification (juce::Justification::centred); nameBox.setInputRestrictions (28);
    nameBox.setColour (juce::TextEditor::backgroundColourId, juce::Colours::white); nameBox.setColour (juce::TextEditor::textColourId, kTinta); nameBox.setColour (juce::TextEditor::outlineColourId, kSuave); nameBox.setColour (juce::TextEditor::focusedOutlineColourId, kRojo); nameBox.setColour (juce::CaretComponent::caretColourId, kTinta);
    nameBox.onEscapeKey = [this] { nameBox.giveAwayKeyboardFocus(); nameBox.setVisible (false); };
    nameBox.onReturnKey = [this]
    {
        const auto n = nameBox.getText().trim(); nameBox.giveAwayKeyboardFocus(); nameBox.setVisible (false); if (n.isEmpty()) return;
        const auto p = proc.currentAsPreset (n); if (savePreset (p)) { proc.apvts.state.setProperty ("preset", n, nullptr); loadCurrent(); }
        else juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Misstakers", "No pude guardar el preset en " + presetFolder().getFullPathName());
    };
    night = proc.on ("congelar") ? 1.0f : 0.0f;
    addAndMakeVisible (tuning); tuning.setBounds (212, 314, 214, 46); tuning.setTooltip (u8 ("Toc\xc3\xa1 para cambiar la afinaci\xc3\xb3n.")); tuning.onClick = [this] { tuningMenu(); };
    refresh(); startTimerHz (30);
}
void Table::refresh() { loadCurrent(); repaint(); }
void Table::loadCurrent()
{
    const auto n = proc.apvts.state.getProperty ("preset").toString(); current = {};
    for (auto& p : userPresets()) if (p.name == n) current = p;
    if (current.name.isEmpty()) for (auto& p : factoryPresets()) if (p.name == n) current = p;
    repaint();
}
void Table::askName()
{
    juce::String name = current.user ? current.name : juce::String();
    for (int i = 1; name.isEmpty(); ++i) if (! presetFile ("mi preset " + juce::String (i)).existsAsFile()) name = "mi preset " + juce::String (i);
    // el menu tarda un instante en devolver el teclado
    juce::Timer::callAfterDelay (150, [safe = juce::Component::SafePointer<Table> (this), name]
    {
        if (! safe) return; auto& n = safe->nameBox; n.setText (name, false); n.setVisible (true); safe->getTopLevelComponent()->toFront (true); n.grabKeyboardFocus(); n.selectAll(); safe->repaint();
    });
}
void Table::presetMenu()
{
    const auto mine = userPresets(); const int nf = (int) factoryPresets().size();
    juce::PopupMenu m; m.setLookAndFeel (&look);
    for (int i = 0; i < nf; ++i) m.addItem (i + 1, factoryPresets()[(size_t) i].name, true, ! current.user && current.name == factoryPresets()[(size_t) i].name);
    if (! mine.empty()) { m.addSectionHeader (u8 ("los m\xc3\xados")); for (int i = 0; i < (int) mine.size(); ++i) m.addItem (1000 + i, mine[(size_t) i].name, true, current.user && current.name == mine[(size_t) i].name); }
    m.addSeparator(); m.addItem (500, "guardar lo que suena...");
    if (! mine.empty()) { juce::PopupMenu del; del.setLookAndFeel (&look); for (int i = 0; i < (int) mine.size(); ++i) del.addItem (5000 + i, mine[(size_t) i].name); m.addSubMenu ("borrar", del); }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (tag), [safe = juce::Component::SafePointer<Table> (this), mine, nf] (int r)
    {
        if (! safe || r == 0) return;
        if (r <= nf) safe->proc.applyPreset (factoryPresets()[(size_t) (r - 1)]);
        else if (r == 500) { safe->askName(); return; }
        else if (r >= 5000) presetFile (mine[(size_t) (r - 5000)].name).deleteFile();
        else safe->proc.applyPreset (mine[(size_t) (r - 1000)]);
        safe->loadCurrent();
    });
}
void Table::toggleTuner()
{
    proc.tunerOn = ! proc.tunerOn; proc.tuner.clear();
    active = -1; silent = 1000; histN = 0; repaint();
}

float Table::branchY (float x)
{
    static const float p[][2] = { { 84, 184 }, { 150, 174 }, { 240, 177 }, { 330, 175 }, { 420, 168 }, { 500, 163 }, { 536, 157 } };
    for (int i = 0; i < 6; ++i) if (x <= p[i + 1][0]) return juce::jmap (x, p[i][0], p[i + 1][0], p[i][1], p[i + 1][1]) - 6;
    return 151;
}

void Table::timerCallback()
{
    const bool tunerOn = proc.tunerOn; const double hz = tunerOn ? proc.tuner.detect() : 0.0; const auto notes = me::tunings()[(size_t) proc.getTuning()].notes; const int before = active;
    if (hz > 0)
    {
        int best = 0; double bc = 1e9;
        for (int s = 0; s < 6; ++s) { const double c = 1200 * std::log2 (hz / me::noteHz (notes[(size_t) s])); if (std::abs (c) < std::abs (bc)) { bc = c; best = s; } }
        if (std::abs (bc) < 350)
        {
            if (best != active || silent > 12) histN = 0;
            active = best; silent = 0; hist[(size_t) (histN++ % 5)] = bc;
            auto h = hist; const int m = juce::jmin (histN, 5); std::sort (h.begin(), h.begin() + m); cents = h[(size_t) (m / 2)];
            shown = histN == 1 ? cents : shown + 0.35 * (cents - shown);
        }
        else ++silent;
    }
    else ++silent;
    if (silent > 75) active = -1;

    const float tx = ! tunerOn ? 300.0f : active < 0 ? 420.0f : juce::jlimit (172.0f, 478.0f, 300.0f + (float) shown * 3.4f), dx = tx - birdX;
    birdX += dx * 0.28f; const bool moving = std::abs (dx) > 5; hop = moving ? hop + 0.8f : 0;
    if (std::abs (birdX - 300) > 6) birdLeft = birdX > 300;
    const int rainNow = proc.chorusMode(); const float rainBefore = std::floor (rain / 3); if (rainNow) rain += rainNow == 1 ? 1.0f : rainNow == 2 ? 1.5f : 2.2f; const bool dirty = rainNow != raining; raining = rainNow; if (dirty) repaint();
    // de dia a noche cuando se congela
    const float nt = proc.on ("congelar") ? 1.0f : 0.0f; if (std::abs (nt - night) > 0.001f) { night = juce::jlimit (0.0f, 1.0f, night + (nt > night ? 0.045f : -0.03f)); repaint (0, 60, 760, 330); }

    // hamacas: cada nota da un empujoncito a favor del movimiento
    const float pk = proc.played.exchange (0); const float hit = pk > 0.012f ? juce::jmax (0.0f, pk - lastPeak * 0.8f) : 0.0f; lastPeak = juce::jmax (pk, lastPeak * 0.86f);
    bool sw = false;
    for (auto& s : swings)
    {
        const float dt = 1.0f / 30, w0 = 2 * me::kPi * s.hz; if (hit > 0.01f) s.vel += (s.vel >= 0 ? 1.0f : -1.0f) * juce::jmin (0.40f, 0.12f + 1.1f * hit) * (1.0f - juce::jmin (1.0f, std::abs (s.angle) / 0.40f));
        s.vel += dt * (-w0 * w0 * std::sin (s.angle) - 0.32f * s.vel); s.angle = juce::jlimit (-0.45f, 0.45f, s.angle + dt * s.vel); sw = sw || std::abs (s.angle) > 0.004f || std::abs (s.vel) > 0.01f;
    }
    if (sw || swinging) repaint (536, 200, 160, 128); swinging = sw;

    // el nombre del preset lleva un asterisco si se toco algo
    if (tick % 10 == 0) { bool d = false; for (auto& [id, v] : current.values) if (auto* a = proc.apvts.getRawParameterValue (id)) d = d || std::abs (a->load() - v) > 0.02f; if (d != touched) { touched = d; repaint (560, 10, 200, 60); } }

    // como en stop motion: las figuras "respiran" a pocos cuadros por segundo
    const bool boil = ++tick % 6 == 0; if (boil) frame = (frame + 1) % 3;
    if (cinta.getValue() > 0.05) { turn += 0.02f + 0.006f * (float) cinta.getValue(); if (tick % 2 == 0) cinta.spin (turn); }
    if (dirty || active != before || silent == 0) repaint (30, 76, 700, 294); // cambia el texto o el estado
    if (moving || birdMoved) repaint (150, 76, 350, 122);
    else if (boil) { repaint (juce::roundToInt (birdX) - 52, 84, 104, 112); }
    birdMoved = moving;
    if (boil) repaint (540, 72, 176, 126);
    if (rainNow && std::floor (rain / 3) != rainBefore) repaint (540, 120, 172, 200);
    const int fz = proc.freeze.state; if (fz != lastFreeze) { lastFreeze = fz; repaint (405, 80, 115, 62); }
}

void Table::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    const float sc = juce::jmax (0.25f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (std::abs (sc - bgScale) > 0.001f)
    {
        bgScale = sc; const int bw = juce::roundToInt ((float) getWidth() * sc), bh = juce::roundToInt ((float) getHeight() * sc);
        dia_ = fondo.rescaled (bw, bh, juce::Graphics::highResamplingQuality); noche_ = noche.rescaled (bw, bh, juce::Graphics::highResamplingQuality);
    }
    const auto toPhysical = juce::AffineTransform::scale (1.0f / sc);
    if (night < 1) { g.setOpacity (1); g.drawImageTransformed (dia_, toPhysical); }
    if (night > 0) { g.setOpacity (night); g.drawImageTransformed (noche_, toPhysical); g.setOpacity (1); }
    g.setImageResamplingQuality (juce::Graphics::mediumResamplingQuality);
    const auto tinta = kTinta.interpolatedWith (kCrema, night), verde = kVerde.interpolatedWith (juce::Colour (0xffb9e07a), night);
    put (g, etiqueta, 560, 10);
    if (! nameBox.isVisible())
    {
        g.setFont (look.small (17)); g.setColour (tag.isOver() ? kRojo : kTinta); g.drawFittedText (current.name.isEmpty() ? juce::String ("presets") : current.name + (touched ? " *" : ""), 580, 26, 134, 26, juce::Justification::centred, 1, 0.8f);
        juce::Path t2; t2.addTriangle (718, 36, 728, 36, 723, 42); g.fillPath (t2);
    }
    for (auto& s : swings) { g.setOpacity (1); g.drawImageTransformed (columpio, juce::AffineTransform::translation (-60, -24).scaled (0.5f).followedBy ({ 1, std::sin (s.angle), 0, 0, std::cos (s.angle), 0 }).translated (s.x, 213)); }
    put (g, sol, 440, 82, 1 - night); put (g, luna, 440, 82, night); g.setOpacity (1);
    const auto f = (size_t) frame; const bool ok = active >= 0 && std::abs (shown) < 3;

    // nube
    if (raining) for (int i = 0; i < 8 + 4 * raining; ++i) { const float t = std::fmod (std::floor (rain / 3) * 0.07f + (float) i * 0.37f, 1.0f); put (g, gota, 548 + (float) (i % 9) * 16.5f, 132 + t * 158, juce::jmin (1.0f, 4 * (1 - t)) * juce::jmin (1.0f, t * 6)); }
    put (g, raining ? llueve[f] : nube[f], 540, 72);

    // pajaro y nido
    const float near = juce::jmax (0.0f, 1 - std::abs (birdX - 300) / 42), y = branchY (birdX) - 3 * near - std::abs (std::sin (hop)) * 9;
    const bool tunerOn = proc.tunerOn; const auto& b = ok ? canta[f] : ! tunerOn && std::abs (birdX - 300) < 12 ? duerme[f] : pajaro[f]; g.setOpacity (1);
    g.drawImageTransformed (b, birdLeft ? juce::AffineTransform::scale (-0.5f, 0.5f).translated (birdX + 48, y - 66) : juce::AffineTransform::scale (0.5f).translated (birdX - 48, y - 66));
    put (g, nido, 235, 126); g.setOpacity (1);

    // lo que dice el afinador
    const auto& t = me::tunings()[(size_t) proc.getTuning()];
    auto text = [&] (const juce::String& s, float size, juce::Colour c, int x, int y, int w, int h, bool note = false) { g.setFont (note ? look.small (size) : look.font (size)); g.setColour (c); g.drawFittedText (s, x, y, w, h, juce::Justification::centred, 1, 0.7f); };
    if (active >= 0)
    {
        const int c = std::abs (juce::roundToInt (shown)); const auto col = ok ? verde : tinta;
        text (me::noteName (t.notes[(size_t) active], false), 46, col, 260, 182, 140, 38);
        text (ok ? u8 ("\xc2\xa1" "ah\xc3\xad est\xc3\xa1!") : (shown < 0 ? u8 ("tens\xc3\xa1") : u8 ("afloj\xc3\xa1")) + " (" + juce::String (c) + " cents)", 23, col, 240, 216, 180, 24);
    }
    else if (tunerOn) text (u8 ("toc\xc3\xa1 una cuerda"), 24, tinta, 240, 204, 180, 26);
    else { text ("afinador apagado", 23, tinta, 240, 190, 180, 24); g.setFont (look.small (17)); g.setColour (tinta); g.drawText (u8 ("toc\xc3\xa1 el p\xc3\xa1jaro"), 230, 212, 200, 20, juce::Justification::centred, false); }

    const int fz = proc.freeze.state; const bool frozen = proc.on ("congelar");
    text (! frozen ? juce::String ("congelar") : fz == 2 ? juce::String ("congelado") : u8 ("toc\xc3\xa1 algo..."), 16.5f, sun.isOver() ? juce::Colour (0xffffd98a) : kCrema, 412, 121, 100, 18);

    // las seis cuerdas, sobre el pasto
    for (int s = 0; s < 6; ++s)
        text (me::noteName (t.notes[(size_t) s], false), s == active ? 38.0f : 28.0f, s == active ? (ok ? juce::Colour (0xffc9e08a) : juce::Colour (0xffffc45e)) : kCrema.withAlpha (tuning.isOver() ? 1.0f : tunerOn ? 0.85f : 0.55f), 212 + s * 32, 317, 38, 40);
    juce::Path tri; tri.addTriangle (409, 334, 419, 334, 414, 340); g.setColour (kCrema.withAlpha (0.85f)); g.fillPath (tri);

    // botones del chorus
    for (int i = 0; i < 2; ++i)
    {
        const bool in = (raining >> i) & 1; const float x = 532 + (float) i * 46; put (g, boton[(size_t) (i * 2 + (in ? 1 : 0))], x, 390); g.setOpacity (1);
        g.setFont (look.font (23)); g.setColour (kTinta); g.drawText (i ? "II" : "I", juce::Rectangle<float> (x, 416, 60, 30), juce::Justification::centred, false);
    }
    text ("Chorus Juno", 20.5f, raining ? kRojo : kTinta, 533, 478, 104, 26);
    static const char* modo[] = { "apagado", "lento y ancho", "m\xc3\xa1s movido", "vibrato r\xc3\xa1pido" };
    g.setFont (look.small (15.5f)); g.setColour (kSuave); g.drawFittedText (u8 (modo[juce::jlimit (0, 3, raining)]), 533, 501, 104, 20, juce::Justification::centred, 1, 0.8f);
    const auto slot = proc.namSlot(); const bool own = proc.on ("captura") && slot.path.isNotEmpty();
    text (! own ? juce::String ("ampli") : slot.loading ? juce::String ("cargando...") : slot.error.isNotEmpty() ? slot.error : juce::File (slot.path).getFileNameWithoutExtension(), 20, own && slot.error.isNotEmpty() ? juce::Colour (0xffffa08a) : kCrema, 424, 342, 100, 22);
}

void Table::tuningMenu()
{
    juce::PopupMenu m; m.setLookAndFeel (&look);
    for (size_t i = 0; i < me::tunings().size(); ++i) m.addItem ((int) i + 1, u8 (me::tunings()[i].name), true, (int) i == proc.getTuning());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (tuning), [safe = juce::Component::SafePointer<Table> (this)] (int r) { if (safe && r > 0) { safe->proc.setTuning (r - 1); safe->active = -1; safe->silent = 1000; safe->repaint(); } });
}
void Table::ampMenu()
{
    const auto slot = proc.namSlot(); const bool has = slot.path.isNotEmpty(), own = proc.on ("captura") && has;
    juce::PopupMenu m; m.setLookAndFeel (&look);
    m.addItem (1, "ampli de la casa", true, ! own);
    if (has) m.addItem (2, juce::File (slot.path).getFileNameWithoutExtension(), true, own);
    m.addItem (3, "cargar un ampli .nam...");
    if (own) { m.addSeparator(); m.addItem (4, "sumarle gabinete", true, proc.on ("gabinete")); }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (amp), [safe = juce::Component::SafePointer<Table> (this)] (int r)
    {
        if (! safe) return; auto& q = safe->proc;
        if (r == 1) q.setParam ("captura", 0); if (r == 2) q.setParam ("captura", 1); if (r == 3) safe->chooseNam(); if (r == 4) q.setParam ("gabinete", q.on ("gabinete") ? 0.0f : 1.0f);
        safe->repaint();
    });
}
void Table::chooseNam()
{
    chooser = std::make_unique<juce::FileChooser> (u8 ("Eleg\xc3\xad un ampli .nam"), juce::File (proc.namSlot().path), "*.nam");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& c) { if (c.getResult() != juce::File()) { proc.loadNam (c.getResult()); proc.setParam ("captura", 1); repaint(); } });
}
} // namespace ui

//============================================================================== Ventana
MidwestEditor::MidwestEditor (MidwestProcessor& p) : AudioProcessorEditor (p), proc (p), table (p, look)
{
    setLookAndFeel (&look); addAndMakeVisible (table); table.setSize (W, H); proc.addChangeListener (this);
    const int w = juce::jlimit (W * 3 / 4, W * 2, (int) proc.apvts.state.getProperty ("width", W)); // antes de setResizeLimits, que ya dispara resized()
    setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) W / H); setResizeLimits (W * 3 / 4, H * 3 / 4, W * 2, H * 2);
    setSize (w, juce::roundToInt (w * (double) H / W));
}
MidwestEditor::~MidwestEditor() { proc.tunerOn = false; /* que la guitarra no quede muda con la ventana cerrada */ proc.removeChangeListener (this); setLookAndFeel (nullptr); }
void MidwestEditor::resized() { table.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W)); proc.apvts.state.setProperty ("width", getWidth(), nullptr); }
void MidwestEditor::filesDropped (const juce::StringArray& f, int, int) { proc.loadNam (juce::File (f[0])); proc.setParam ("captura", 1); }
