#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    struct Preset { const char* name; float v[8]; };   // tone, decay, pick, slap, sub, mute, drive, volume(dB)

    const Preset presets[] =
    {
        { "Disco Round",       { 0.35f, 0.55f, 0.80f, 0.00f, 0.35f, 0.20f, 0.15f, -3.0f } },
        { "Studio 54 Octaves", { 0.55f, 0.50f, 0.45f, 0.25f, 0.30f, 0.10f, 0.20f, -3.0f } },
        { "Funk Slap",         { 0.85f, 0.40f, 0.10f, 0.80f, 0.15f, 0.15f, 0.25f, -4.0f } },
        { "Pop & Thump",       { 0.90f, 0.35f, 0.05f, 1.00f, 0.20f, 0.30f, 0.30f, -4.0f } },
        { "Motown Thump",      { 0.20f, 0.40f, 0.90f, 0.00f, 0.50f, 0.55f, 0.10f, -2.0f } },
        { "Dark Boogie",       { 0.25f, 0.70f, 0.70f, 0.10f, 0.55f, 0.00f, 0.35f, -4.0f } },
        { "Palm Mute Groove",  { 0.40f, 0.30f, 0.50f, 0.10f, 0.25f, 0.80f, 0.15f, -2.0f } },
        { "Sub Funk",          { 0.15f, 0.80f, 0.95f, 0.00f, 0.80f, 0.00f, 0.20f, -5.0f } },
        { "Nu-Disco Pluck",    { 0.70f, 0.45f, 0.30f, 0.35f, 0.30f, 0.35f, 0.30f, -4.0f } },
    };

    const char* paramIds[] = { "tone", "decay", "pick", "slap", "sub", "mute", "drive", "volume" };
}

BassicsProcessor::BassicsProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "BASSICS", createLayout())
{
    pTone   = apvts.getRawParameterValue ("tone");
    pDecay  = apvts.getRawParameterValue ("decay");
    pPick   = apvts.getRawParameterValue ("pick");
    pSlap   = apvts.getRawParameterValue ("slap");
    pSub    = apvts.getRawParameterValue ("sub");
    pMute   = apvts.getRawParameterValue ("mute");
    pDrive  = apvts.getRawParameterValue ("drive");
    pVolume = apvts.getRawParameterValue ("volume");
}

juce::AudioProcessorValueTreeState::ParameterLayout BassicsProcessor::createLayout()
{
    using namespace juce;

    auto pct = AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; })
        .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue() / 100.0f; });

    AudioProcessorValueTreeState::ParameterLayout layout;

    auto add = [&] (const char* id, const char* name, float def)
    {
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name,
                                                           NormalisableRange<float> (0.0f, 1.0f, 0.001f), def, pct));
    };

    add ("tone",  "Tone",     0.35f);
    add ("decay", "Decay",    0.55f);
    add ("pick",  "Pick Pos", 0.80f);
    add ("slap",  "Slap",     0.00f);
    add ("sub",   "Sub",      0.35f);
    add ("mute",  "Mute",     0.20f);
    add ("drive", "Drive",    0.15f);

    auto db = AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; })
        .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue(); });

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "volume", 1 }, "Volume",
                                                       NormalisableRange<float> (-24.0f, 6.0f, 0.1f), -3.0f, db));
    return layout;
}

int BassicsProcessor::getNumPrograms() { return (int) (sizeof (presets) / sizeof (presets[0])); }

const juce::String BassicsProcessor::getProgramName (int index)
{
    if (index >= 0 && index < getNumPrograms()) return presets[index].name;
    return {};
}

void BassicsProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= getNumPrograms()) return;
    currentProgram = index;
    for (int i = 0; i < 8; ++i)
        if (auto* p = apvts.getParameter (paramIds[i]))
            p->setValueNotifyingHost (p->convertTo0to1 (presets[index].v[i]));
}

void BassicsProcessor::prepareToPlay (double sampleRate, int)
{
    for (auto& v : voices) v.prepare (sampleRate);
    volumeSmooth.reset (sampleRate, 0.02);
    volumeSmooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pVolume->load()));
}

bool BassicsProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void BassicsProcessor::handleMidi (const juce::MidiMessage& m, const BassParams& p)
{
    if (m.isNoteOn())
    {
        const int note = m.getNoteNumber();
        BassVoice* target = nullptr;

        for (auto& v : voices) if (v.isActive() && v.getNote() == note) { target = &v; break; }
        if (target == nullptr)
            for (auto& v : voices) if (! v.isActive()) { target = &v; break; }
        if (target == nullptr)
        {
            target = &voices[0];
            for (auto& v : voices) if (v.getAge() < target->getAge()) target = &v;
        }
        target->noteOn (note, m.getFloatVelocity(), p, ++voiceCounter);
    }
    else if (m.isNoteOff())
    {
        for (auto& v : voices)
            if (v.isActive() && ! v.isReleased() && v.getNote() == m.getNoteNumber())
                v.noteOff();
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        for (auto& v : voices) if (v.isActive()) v.noteOff();
    }
}

void BassicsProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();

    // merge notes played on the plugin's on-screen keyboard
    keyboardState.processNextMidiBuffer (midi, 0, n, true);

    BassParams p;
    p.tone = pTone->load();   p.decay = pDecay->load(); p.pick = pPick->load();
    p.slap = pSlap->load();   p.sub = pSub->load();     p.mute = pMute->load();

    for (auto& v : voices) if (v.isActive()) v.setParams (p);

    float* out = buffer.getWritePointer (0);

    auto renderVoices = [&] (int start, int count)
    {
        if (count <= 0) return;
        for (auto& v : voices) if (v.isActive()) v.render (out + start, count);
    };

    int pos = 0;
    for (const auto meta : midi)
    {
        const int ev = juce::jlimit (pos, n, meta.samplePosition);
        renderVoices (pos, ev - pos);
        pos = ev;
        handleMidi (meta.getMessage(), p);
    }
    renderVoices (pos, n - pos);

    // drive (soft saturation) + volume
    const float k = 1.0f + pDrive->load() * 8.0f;
    const float makeup = 1.0f / std::sqrt (k);
    volumeSmooth.setTargetValue (juce::Decibels::decibelsToGain (pVolume->load()));

    for (int i = 0; i < n; ++i)
        out[i] = std::tanh (k * out[i]) * makeup * volumeSmooth.getNextValue();

    for (int ch = 1; ch < buffer.getNumChannels(); ++ch)
        buffer.copyFrom (ch, 0, buffer, 0, 0, n);
}

juce::AudioProcessorEditor* BassicsProcessor::createEditor() { return new BassicsEditor (*this); }

void BassicsProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void BassicsProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            currentProgram = juce::jlimit (0, getNumPrograms() - 1, (int) vt.getProperty ("program", 0));
            apvts.replaceState (vt);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BassicsProcessor(); }
