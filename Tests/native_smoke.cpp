// Actual JUCE processor smoke test, linked separately for each chapter.
#include "MawProcessorBase.h"
#include <cmath>
#include <iostream>
#include <memory>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
    if (! p) return 1;
    const auto fail = [&] (const char* why) {
        std::cerr << p->getName().toStdString() << ": " << why << '\n';
        return 1;
    };
    const auto& params = p->getParameters();
    const auto setNormalized = [] (juce::AudioProcessorParameter& parameter, float value) {
        // AudioParameterBool stores the input float, but APVTS serializes its
        // legal 0/1 state. Model host steps, not unsupported fractional states.
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (&parameter))
            value = ranged->convertTo0to1 (ranged->convertFrom0to1 (value));
        parameter.setValueNotifyingHost (value);
    };
    juce::MemoryBlock original;
    p->getStateInformation (original);
    if (original.getSize() == 0 || params.isEmpty()) return fail ("empty state");
    for (auto* param : params) setNormalized (*param, 0.71f);
    juce::Array<float> expected;
    for (auto* param : params) expected.add (param->getValue());
    juce::MemoryBlock saved;
    p->getStateInformation (saved);
    for (auto* param : params) setNormalized (*param, 0.13f);
    p->setStateInformation (saved.getData(), (int) saved.getSize());
    for (int i = 0; i < params.size(); ++i)
        if (std::abs (params[i]->getValue() - expected[i]) > 1.0e-4f)
        {
            std::cerr << params[i]->getName (64).toStdString() << ": expected " << expected[i]
                      << ", recalled " << params[i]->getValue() << '\n';
            return fail ("parameter state recall mismatch");
        }

    for (auto rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (int channels : { 1, 2 })
        {
            auto layout = p->getBusesLayout();
            const auto set = channels == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo();
            layout.inputBuses.set (0, set);
            layout.outputBuses.set (0, set);
            if (! p->setBusesLayout (layout)) return fail ("advertised mono/stereo layout refused");
            p->setStateInformation (original.getData(), (int) original.getSize());
            p->prepareToPlay (rate, 127);
            juce::MidiBuffer midi;
            int position = 0;
            for (int block = 0; block < 128; ++block)
            {
                if (block == 32 || block == 64 || block == 96)
                    for (auto* param : params)
                        setNormalized (*param, block == 32 ? 0.0f : block == 64 ? 1.0f : 0.5f);
                constexpr int sizes[] = { 0, 1, 17, 127, 513, 64, 257, 32 };
                const int n = sizes[block % 8];
                juce::AudioBuffer<float> audio (channels, n);
                for (int c = 0; c < channels; ++c)
                    for (int i = 0; i < n; ++i)
                        audio.setSample (c, i, 0.2f * std::sin ((float) (position + i) * 6.2831853f * (c == 0 ? 440.0f : 739.0f) / (float) rate));
                p->processBlock (audio, midi);
                for (int c = 0; c < channels; ++c)
                    for (int i = 0; i < n; ++i)
                        if (! std::isfinite (audio.getSample (c, i))) return fail ("non-finite sample");
                position += n;
            }
            p->releaseResources();
            std::cout << p->getName().toStdString() << ": " << rate << " Hz / " << channels << " channels: " << position << " frames finite\n";
        }
    return 0;
}
