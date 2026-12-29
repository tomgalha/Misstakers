// Mini host: carga el .vst3 ya compilado como lo haria un DAW.
#include <juce_audio_utils/juce_audio_utils.h>
#include <iostream>
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; juce::VST3PluginFormat fmt; juce::OwnedArray<juce::PluginDescription> d;
    if (argc < 2) return 1;
    fmt.findAllTypesForFile (d, juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[1])).getFullPathName());
    std::cout << "plugins: " << d.size() << std::endl; if (d.isEmpty()) return 2;
    for (int pass = 0; pass < 3; ++pass)
    {
        juce::String err; auto p = fmt.createInstanceFromDescription (*d[0], pass == 1 ? 44100.0 : 48000.0, 512, err); if (! p) { std::cout << err << std::endl; return 3; }
        p->enableAllBuses(); p->prepareToPlay (pass == 1 ? 44100.0 : 48000.0, 512);
        juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; double ph = 0; float pk = 0;
        auto go = [&] (int blocks) { pk = 0; for (int k = 0; k < blocks; ++k) { for (int i = 0; i < 512; ++i) { ph += 220 / 48000.0; const float s = 0.1f * (float) std::sin (6.283185307 * ph); b.setSample (0, i, s); b.setSample (1, i, s); } p->processBlock (b, m); pk = std::max (pk, b.getMagnitude (0, 512)); } };
        go (200); std::cout << d[0]->name << " / " << d[0]->manufacturerName << " params " << p->getParameters().size() << " pico " << pk << std::endl;
        if (argc > 2) // mete una captura .nam en el estado, como al abrir un proyecto guardado
        {
            float res[2] = {};
            for (int k = 0; k < 2; ++k)
            {
                juce::MemoryBlock mb, in; p->getStateInformation (mb); auto outer = juce::AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize());
                auto* comp = outer->getChildByName ("IComponent"); in.fromBase64Encoding (comp->getAllSubText()); auto st = juce::AudioProcessor::getXmlFromBinary (in.getData(), (int) in.getSize());
                st->setAttribute ("nam", k == 0 ? juce::String ("/no/existe.nam") : juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[2])).getFullPathName());
                if (k == 0 && juce::File::getSeparatorChar() == '\\') st->setAttribute ("nam", "C:\\no.nam");
                for (auto* c : st->getChildIterator()) if (c->getStringAttribute ("id") == "captura") c->setAttribute ("value", 1);
                juce::MemoryBlock mod; juce::AudioProcessor::copyXmlToBinary (*st, mod); comp->deleteAllTextElements(); comp->addTextElement (mod.toBase64Encoding());
                juce::MemoryBlock fin; juce::AudioProcessor::copyXmlToBinary (*outer, fin); p->setStateInformation (fin.getData(), (int) fin.getSize());
                juce::Thread::sleep (1500); go (100); go (100); res[k] = pk;
            }
            std::cout << "sin captura " << res[0] << "  con captura " << res[1] << (std::abs (res[0] - res[1]) > 0.005f ? "  (la captura suena)" : "  LA CAPTURA NO CARGO") << std::endl;
        }
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor()); if (! ed) return 4;
        ed->addToDesktop (juce::ComponentPeer::windowHasTitleBar); ed->setVisible (true); ed->setTopLeftPosition (20, 40);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (pass == 2 && argc > 3 ? 14000 : 1200); std::cout << "ventana " << ed->getWidth() << "x" << ed->getHeight() << std::endl;
        ed.reset(); juce::MemoryBlock mb; p->getStateInformation (mb); p->setStateInformation (mb.getData(), (int) mb.getSize()); go (20); p->releaseResources();
    }
    std::cout << "OK" << std::endl; return 0;
}
