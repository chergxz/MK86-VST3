#include "PluginProcessor.h"
#include "PluginEditor.h"

MK86AudioProcessor::MK86AudioProcessor()
    : AudioProcessor(BusesProperties()
                     .withInput("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "MK86_PARAMS", createParameterLayout())
{
    loadStylePreset(0);
}

juce::AudioProcessorValueTreeState::ParameterLayout MK86AudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("inputGain", 1), "Voltage (dB)",
        juce::NormalisableRange<float>(-18.0f, 24.0f, 0.1f), 0.0f));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("gateThresh", 1), "Noise Gate (dB)",
        juce::NormalisableRange<float>(-80.0f, -20.0f, 0.5f), -52.0f));

    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("toneMode", 1), "Timbre Mode",
        juce::StringArray{ "1: Clean SC", "2: madk1d", "3: Dark/Tewiq", "4: Hyper Air" }, 1));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("pressure", 1), "Pressure (Comp)",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 78.0f));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("deEsser", 1), "De-Esser",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 68.0f));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("saturation", 1), "Saturation",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 72.0f));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("hyperComp", 1), "Hyper OTT",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 55.0f));

    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("driveMode", 1), "madk1d Drive Mode",
        juce::StringArray{ "OFF", "MODE 1: Crunch", "MODE 2: Fuzz" }, 1));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("driveAmount", 1), "Overdrive Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 38.0f));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("bitcrush", 1), "Bitcrush",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 0.0f));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("width", 1), "Stereo Width",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 0.0f));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("reverbMix", 1), "Reverb Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 18.0f));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("delayMix", 1), "Delay Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 14.0f));

    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("delayDiv", 1), "Delay Time",
        juce::StringArray{ "1/4", "1/8", "1/8D", "1/16" }, 1));

    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("delayPingPong", 1), "Ping-Pong", true));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("outputGain", 1), "Output (dB)",
        juce::NormalisableRange<float>(-18.0f, 12.0f, 0.1f), 0.0f));

    return { p.begin(), p.end() };
}

const juce::String MK86AudioProcessor::getProgramName(int index)
{
    switch (index)
    {
        case 0: return "madk1d (Aggressive)";
        case 1: return "tewiq (Dark Lo-Fi)";
        case 2: return "cardinparis (Hyper Air)";
        case 3: return "SC Doubles / Adlibs";
        default: return "madk1d (Aggressive)";
    }
}

void MK86AudioProcessor::loadStylePreset(int index)
{
    currentPresetIndex = juce::jlimit(0, 3, index);

    auto setParam = [this](const juce::String& id, float value)
    {
        if (auto* param = apvts.getParameter(id))
            param->setValueNotifyingHost(param->convertTo0to1(value));
    };

    if (currentPresetIndex == 0) // madk1d
    {
        setParam("toneMode", 1.0f);
        setParam("pressure", 82.0f);
        setParam("deEsser", 72.0f);
        setParam("saturation", 78.0f);
        setParam("hyperComp", 62.0f);
        setParam("driveMode", 1.0f);
        setParam("driveAmount", 42.0f);
        setParam("bitcrush", 0.0f);
        setParam("width", 0.0f);
        setParam("reverbMix", 16.0f);
        setParam("delayMix", 12.0f);
        setParam("delayDiv", 1.0f);
        setParam("delayPingPong", 1.0f);
    }
    else if (currentPresetIndex == 1) // tewiq
    {
        setParam("toneMode", 2.0f);
        setParam("pressure", 74.0f);
        setParam("deEsser", 60.0f);
        setParam("saturation", 66.0f);
        setParam("hyperComp", 48.0f);
        setParam("driveMode", 1.0f);
        setParam("driveAmount", 28.0f);
        setParam("bitcrush", 24.0f);
        setParam("width", 12.0f);
        setParam("reverbMix", 30.0f);
        setParam("delayMix", 22.0f);
        setParam("delayDiv", 2.0f);
        setParam("delayPingPong", 1.0f);
    }
    else if (currentPresetIndex == 2) // cardinparis
    {
        setParam("toneMode", 3.0f);
        setParam("pressure", 78.0f);
        setParam("deEsser", 76.0f);
        setParam("saturation", 48.0f);
        setParam("hyperComp", 74.0f);
        setParam("driveMode", 0.0f);
        setParam("driveAmount", 0.0f);
        setParam("bitcrush", 0.0f);
        setParam("width", 18.0f);
        setParam("reverbMix", 26.0f);
        setParam("delayMix", 20.0f);
        setParam("delayDiv", 1.0f);
        setParam("delayPingPong", 1.0f);
    }
    else if (currentPresetIndex == 3) // Doubles / Adlibs
    {
        setParam("toneMode", 2.0f);
        setParam("pressure", 88.0f);
        setParam("deEsser", 65.0f);
        setParam("saturation", 65.0f);
        setParam("hyperComp", 70.0f);
        setParam("driveMode", 1.0f);
        setParam("driveAmount", 30.0f);
        setParam("bitcrush", 18.0f);
        setParam("width", 80.0f);
        setParam("reverbMix", 44.0f);
        setParam("delayMix", 34.0f);
        setParam("delayDiv", 0.0f);
        setParam("delayPingPong", 1.0f);
    }
}

void MK86AudioProcessor::startAutoMix()
{
    autoMixTotalSamples = std::max(1, static_cast<int>(currentSampleRate * 2.5));
    autoMixSamplesLeft = autoMixTotalSamples;
    autoMixSumSq = 0.0;
    autoMixNoiseFloor = 1.0;
    autoMixCount = 0;
    autoMixProgress.store(0.0f);
    autoMixState.store(1);
}

void MK86AudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    gate.prepare(sampleRate);
    hpf1.reset(); hpf2.reset();
    eqLowMid.reset(); eqPresence.reset(); eqAir.reset();
    compressor.prepare(sampleRate);
    deEsser.prepare(sampleRate);
    dcBlocker.reset();
    dcBlocker.setHighPass(sampleRate, 22.0f, 0.7071f);
    hyperOtt.prepare(sampleRate);

    drivePreBp.reset();
    drivePreBp.setBandPass(sampleRate, 2600.0f, 0.85f);

    widener.prepare(sampleRate);
    delay.prepare(sampleRate);

    reverb.setSampleRate(sampleRate);
    juce::Reverb::Parameters rp;
    rp.roomSize = 0.62f;
    rp.damping = 0.45f;
    rp.wetLevel = 1.0f;
    rp.dryLevel = 0.0f;
    rp.width = 1.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters(rp);

    revHp.reset(); revLp.reset();
    revHp.setHighPass(sampleRate, 360.0f, 0.7071f);
    revLp.setLowPass(sampleRate, 6200.0f, 0.7071f);
    revDuckEnv = 0.0f;
    revDuckAtk = std::exp(-1.0f / static_cast<float>(sampleRate * 0.008));
    revDuckRel = std::exp(-1.0f / static_cast<float>(sampleRate * 0.160));
    reverbBuffer.setSize(2, std::max(512, samplesPerBlock));

    lastToneMode = -1;
    updateToneEq(static_cast<int>(*apvts.getRawParameterValue("toneMode")));
}

void MK86AudioProcessor::updateToneEq(int mode)
{
    if (mode == lastToneMode)
        return;
    lastToneMode = mode;

    if (mode == 0) // Clean SC
    {
        hpf1.setHighPass(currentSampleRate, 95.0f, 0.7071f);
        hpf2.setHighPass(currentSampleRate, 95.0f, 0.7071f);
        eqLowMid.setPeak(currentSampleRate, 280.0f, 1.2f, -2.5f);
        eqPresence.setPeak(currentSampleRate, 3200.0f, 1.1f, 2.5f);
        eqAir.setHighShelf(currentSampleRate, 9500.0f, 4.0f);
    }
    else if (mode == 1) // madk1d Aggressive
    {
        hpf1.setHighPass(currentSampleRate, 120.0f, 0.7071f);
        hpf2.setHighPass(currentSampleRate, 120.0f, 0.7071f);
        eqLowMid.setPeak(currentSampleRate, 320.0f, 1.1f, -4.0f);
        eqPresence.setPeak(currentSampleRate, 3000.0f, 1.0f, 4.5f);
        eqAir.setHighShelf(currentSampleRate, 8800.0f, 5.0f);
    }
    else if (mode == 2) // Dark / Tewiq
    {
        hpf1.setHighPass(currentSampleRate, 130.0f, 0.7071f);
        hpf2.setHighPass(currentSampleRate, 130.0f, 0.7071f);
        eqLowMid.setPeak(currentSampleRate, 240.0f, 1.0f, -3.5f);
        eqPresence.setPeak(currentSampleRate, 2100.0f, 1.3f, 3.8f);
        eqAir.setHighShelf(currentSampleRate, 10000.0f, -1.5f);
    }
    else // Hyper Air
    {
        hpf1.setHighPass(currentSampleRate, 105.0f, 0.7071f);
        hpf2.setHighPass(currentSampleRate, 105.0f, 0.7071f);
        eqLowMid.setPeak(currentSampleRate, 350.0f, 1.2f, -3.5f);
        eqPresence.setPeak(currentSampleRate, 3800.0f, 1.1f, 3.0f);
        eqAir.setHighShelf(currentSampleRate, 10500.0f, 6.5f);
    }
}

bool MK86AudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return true;
}

void MK86AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    if (numSamples == 0 || numCh == 0)
        return;

    // Duplicate mono input to stereo if needed
    if (numCh >= 2 && getTotalNumInputChannels() == 1)
        buffer.copyFrom(1, 0, buffer, 0, 0, numSamples);

    const float inGainLin  = mk86::dbToGain(*apvts.getRawParameterValue("inputGain"));
    const float gateDb     = *apvts.getRawParameterValue("gateThresh");
    const int toneMode     = static_cast<int>(*apvts.getRawParameterValue("toneMode"));
    const float pressure   = *apvts.getRawParameterValue("pressure") * 0.01f;
    const float deEss      = *apvts.getRawParameterValue("deEsser") * 0.01f;
    const float satAmt     = *apvts.getRawParameterValue("saturation") * 0.01f;
    const float ottAmt     = *apvts.getRawParameterValue("hyperComp") * 0.01f;
    const int driveMode    = static_cast<int>(*apvts.getRawParameterValue("driveMode"));
    const float driveMix   = *apvts.getRawParameterValue("driveAmount") * 0.01f;
    const float crushAmt   = *apvts.getRawParameterValue("bitcrush") * 0.01f;
    const float widthAmt   = *apvts.getRawParameterValue("width") * 0.01f;
    const float revMix     = *apvts.getRawParameterValue("reverbMix") * 0.01f;
    const float delMix     = *apvts.getRawParameterValue("delayMix") * 0.01f;
    const int delDiv       = static_cast<int>(*apvts.getRawParameterValue("delayDiv"));
    const bool pingPong    = *apvts.getRawParameterValue("delayPingPong") > 0.5f;
    const float outGainLin = mk86::dbToGain(*apvts.getRawParameterValue("outputGain"));

    updateToneEq(toneMode);

    // Host BPM for synced delay
    float bpm = 140.0f;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto hostBpm = pos->getBpm())
                bpm = static_cast<float>(*hostBpm);
        }
    }

    if (reverbBuffer.getNumSamples() < numSamples)
        reverbBuffer.setSize(2, numSamples, false, false, true);

    float* chL = buffer.getWritePointer(0);
    float* chR = (numCh >= 2) ? buffer.getWritePointer(1) : chL;
    float* revL = reverbBuffer.getWritePointer(0);
    float* revR = reverbBuffer.getWritePointer(1);

    float blockInPeak = 0.0f;
    float blockOutPeak = 0.0f;
    float maxGr = 0.0f;

    // Auto-Mix listening pass (measures raw input before inputGain)
    if (autoMixState.load() == 1)
    {
        double blockSq = 0.0;
        for (int i = 0; i < numSamples; ++i)
        {
            float m = 0.5f * (chL[i] + chR[i]);
            blockSq += static_cast<double>(m) * static_cast<double>(m);
        }
        double blockRms = std::sqrt(blockSq / std::max(1, numSamples));
        if (blockRms > 0.002)
        {
            autoMixSumSq += blockSq;
            autoMixCount += numSamples;
        }
        else if (blockRms > 1e-6)
        {
            autoMixNoiseFloor = std::min(autoMixNoiseFloor, blockRms);
        }

        autoMixSamplesLeft -= numSamples;
        float prog = 1.0f - static_cast<float>(std::max(0, autoMixSamplesLeft)) / static_cast<float>(autoMixTotalSamples);
        autoMixProgress.store(std::clamp(prog, 0.0f, 1.0f));

        if (autoMixSamplesLeft <= 0)
        {
            float targetGainDb = 0.0f;
            if (autoMixCount > 100)
            {
                float measuredRmsDb = mk86::gainToDb(static_cast<float>(std::sqrt(autoMixSumSq / autoMixCount)));
                targetGainDb = std::clamp(-14.0f - measuredRmsDb, -12.0f, 22.0f);
            }

            float noiseDb = (autoMixNoiseFloor < 0.5) ? mk86::gainToDb(static_cast<float>(autoMixNoiseFloor)) : -56.0f;
            float targetGateDb = std::clamp(noiseDb + targetGainDb + 6.0f, -72.0f, -34.0f);

            juce::MessageManager::callAsync([this, targetGainDb, targetGateDb]()
            {
                if (auto* pIn = apvts.getParameter("inputGain"))
                    pIn->setValueNotifyingHost(pIn->convertTo0to1(targetGainDb));
                if (auto* pGate = apvts.getParameter("gateThresh"))
                    pGate->setValueNotifyingHost(pGate->convertTo0to1(targetGateDb));
            });

            autoMixState.store(2);
            autoMixProgress.store(1.0f);
        }
    }

    for (int i = 0; i < numSamples; ++i)
    {
        float l = chL[i] * inGainLin;
        float r = (numCh >= 2 ? chR[i] : chL[i]) * inGainLin;

        blockInPeak = std::max(blockInPeak, std::max(std::abs(l), std::abs(r)));

        // 1. Noise Gate
        gate.processSample(l, r, gateDb);

        // 2. Fundamental EQ (24dB/oct HPF + 3-band Tone)
        hpf1.processSample(l, r);
        hpf2.processSample(l, r);
        eqLowMid.processSample(l, r);
        eqPresence.processSample(l, r);
        eqAir.processSample(l, r);

        // 3. Primary Compressor ("Давление")
        compressor.processSample(l, r, pressure);
        maxGr = std::max(maxGr, compressor.getLastGrDb());

        // 4. De-Esser
        deEsser.processSample(l, r, deEss);

        // 5. Analog-style Asymmetric Saturation ("Насыщение")
        if (satAmt > 0.001f)
        {
            float drive = 1.0f + satAmt * 4.2f;
            float bias = satAmt * 0.08f;
            float norm = 1.0f / std::tanh(drive);
            l = std::tanh(l * drive + bias) * norm;
            r = std::tanh(r * drive + bias) * norm;
            dcBlocker.processSample(l, r);
        }

        // 6. Hyper-Compression OTT ("Сжатость")
        hyperOtt.processSample(l, r, ottAmt);

        // 7. madk1d Overdrive ("Перегруз")
        if (driveMode > 0 && driveMix > 0.001f)
        {
            float preL = l, preR = r;
            drivePreBp.processSample(preL, preR);
            float drv = (driveMode == 1) ? 4.5f : 11.0f;
            float distL = (driveMode == 1) ? std::tanh(preL * drv) : std::clamp(preL * drv, -0.75f, 0.75f);
            float distR = (driveMode == 1) ? std::tanh(preR * drv) : std::clamp(preR * drv, -0.75f, 0.75f);

            float blend = driveMix * 0.65f;
            l = l * (1.0f - blend * 0.35f) + distL * blend;
            r = r * (1.0f - blend * 0.35f) + distR * blend;
        }

        // 8. Bitcrusher
        if (crushAmt > 0.001f)
        {
            float srDiv = 1.0f + crushAmt * 9.0f;
            float steps = std::pow(2.0f, 12.0f - crushAmt * 7.5f);
            crushCounter += 1.0f;
            if (crushCounter >= srDiv)
            {
                crushCounter -= srDiv;
                crushHoldL = std::round(l * steps) / steps;
                crushHoldR = std::round(r * steps) / steps;
            }
            float bMix = crushAmt * 0.65f;
            l = l * (1.0f - bMix) + crushHoldL * bMix;
            r = r * (1.0f - bMix) + crushHoldR * bMix;
        }

        // 9. Stereo Widener
        widener.processSample(l, r, widthAmt);

        // Prepare dry send for Reverb before Delay
        float rSendL = l, rSendR = r;
        revHp.processSample(rSendL, rSendR);
        revLp.processSample(rSendL, rSendR);
        revL[i] = rSendL;
        revR[i] = rSendR;

        // 10. Ducking Synced Delay
        delay.processSample(l, r, delMix, bpm, delDiv, pingPong);

        chL[i] = l;
        if (numCh >= 2) chR[i] = r;
    }

    // 11. Ducking Reverb
    if (revMix > 0.001f)
    {
        reverb.processStereo(revL, revR, numSamples);
        for (int i = 0; i < numSamples; ++i)
        {
            float dryPeak = std::max(std::abs(chL[i]), numCh >= 2 ? std::abs(chR[i]) : 0.0f);
            float c = (dryPeak > revDuckEnv) ? revDuckAtk : revDuckRel;
            revDuckEnv = c * revDuckEnv + (1.0f - c) * dryPeak;
            float duck = 1.0f / (1.0f + revDuckEnv * 5.0f);

            chL[i] += revL[i] * revMix * 0.85f * duck;
            if (numCh >= 2) chR[i] += revR[i] * revMix * 0.85f * duck;
        }
    }

    // 12. Output Gain + Soft Safety Limiter
    for (int i = 0; i < numSamples; ++i)
    {
        float l = std::tanh(chL[i] * outGainLin * 0.95f);
        chL[i] = l;
        float r = l;
        if (numCh >= 2)
        {
            r = std::tanh(chR[i] * outGainLin * 0.95f);
            chR[i] = r;
        }
        blockOutPeak = std::max(blockOutPeak, std::max(std::abs(l), std::abs(r)));
    }

    inputLevelDb.store(mk86::gainToDb(blockInPeak));
    outputLevelDb.store(mk86::gainToDb(blockOutPeak));
    compGrDb.store(maxGr);
}

juce::AudioProcessorEditor* MK86AudioProcessor::createEditor()
{
    return new MK86AudioProcessorEditor(*this);
}

void MK86AudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void MK86AudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MK86AudioProcessor();
}
