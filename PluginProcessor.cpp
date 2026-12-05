#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

using namespace dsp2;

// ------------------------------------------------------------------ parameters
juce::AudioProcessorValueTreeState::ParameterLayout VocalChainProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    auto addF = [&] (const char* id, const char* name, float mn, float mx, float def, const juce::String& unit, float skew = 1.0f)
    {
        auto attr = juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([unit] (float v, int) -> juce::String
            {
                if (unit == "Hz") return v >= 1000.f ? juce::String (v / 1000.f, 2) + " kHz" : juce::String ((int) std::round (v)) + " Hz";
                if (unit == "%" || unit == "ms") return juce::String ((int) std::round (v)) + " " + unit;
                return juce::String (v, 1) + " " + unit;
            })
            .withValueFromStringFunction ([] (const juce::String& t) -> float
            {
                float v = t.getFloatValue();
                if (t.containsIgnoreCase ("k")) v *= 1000.f;
                return v;
            });
        p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name,
                     juce::NormalisableRange<float> (mn, mx, 0.01f, skew), def, attr));
    };
    auto addB = [&] (const char* id, const char* name, bool def)
    { p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def)); };
    auto addC = [&] (const char* id, const char* name, juce::StringArray items, int def)
    { p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, items, def)); };

    // Vocal tune
    addB ("tuneOn", "Tune", false);
    addC ("key", "Key", { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0);
    addC ("scale", "Scale", { "Major", "Minor", "Chromatic" }, 0);
    addF ("tuneSpeed", "Tune Speed", 1.f, 200.f, 25.f, "ms", 0.5f);
    // Vocal pitch
    addF ("shift", "Pitch Shift", -12.f, 12.f, 0.f, "st");
    addF ("pitchMix", "Pitch Mix", 0.f, 100.f, 100.f, "%");
    addF ("darkVoice", "Dark Voice", -24.f, 0.f, 0.f, "dB");
    // Preamp
    addF ("warmth", "Warmth", 0.f, 12.f, 0.f, "dB");
    // EQ
    addB ("lowCutOn", "Low Cut On", true);
    addF ("lowCutFreq", "Low Cut", 20.f, 300.f, 80.f, "Hz", 0.5f);
    addF ("eqLow", "EQ Low", -12.f, 12.f, 0.f, "dB");
    addF ("eqMid", "EQ Mid", -12.f, 12.f, 0.f, "dB");
    addF ("eqAir", "EQ Air", -12.f, 12.f, 0.f, "dB");
    // Comp
    addC ("compMode", "Comp Mode", { "FET", "OPTO", "SMART" }, 2);
    addF ("compAmt", "Comp", 0.f, 100.f, 0.f, "%");
    addF ("parallel", "Parallel Comp", -60.f, 0.f, -60.f, "dB");
    addF ("gate", "Gate", -80.f, -20.f, -80.f, "dB");
    // De-esser
    addF ("dsThresh", "De-Ess Thresh", -60.f, 0.f, 0.f, "dB");
    addF ("dsFreq", "De-Ess Freq", 3000.f, 12000.f, 7000.f, "Hz", 0.6f);
    // FX
    addF ("fxDrive", "Drive", 0.f, 100.f, 0.f, "%");
    addF ("fxPhone", "Phone", 0.f, 100.f, 0.f, "%");
    addF ("fxChorus", "Chorus", 0.f, 100.f, 0.f, "%");
    addF ("fxFlanger", "Flanger", 0.f, 100.f, 0.f, "%");
    addF ("fxDoubler", "Doubler", 0.f, 100.f, 0.f, "%");
    // Reverb
    addC ("revType", "Reverb Type", { "HALL", "PLATE", "ROOM" }, 1);
    addF ("revAmt", "Reverb Amount", 0.f, 100.f, 0.f, "%");
    addF ("revLow", "Reverb Low Cut", 20.f, 1000.f, 180.f, "Hz", 0.4f);
    addF ("revHigh", "Reverb High Cut", 1000.f, 20000.f, 8000.f, "Hz", 0.4f);
    // Delay
    addC ("dlyTime", "Delay Time", { "1/4", "1/8", "1/16", "1/2", "1/8 D", "1/4 D" }, 0);
    addB ("dlyPing", "Ping-Pong", true);
    addB ("dlySlap", "Slap", false);
    addF ("dlyAmt", "Delay Amount", 0.f, 100.f, 0.f, "%");
    addF ("dlyFb", "Delay Feedback", 0.f, 90.f, 25.f, "%");
    addF ("dlyLow", "Delay Low Cut", 20.f, 1000.f, 400.f, "Hz", 0.4f);
    addF ("dlyHigh", "Delay High Cut", 1000.f, 20000.f, 4000.f, "Hz", 0.4f);
    // Master
    addF ("inGain", "Input", -24.f, 24.f, 0.f, "dB");
    addF ("outGain", "Output", -24.f, 12.f, 0.f, "dB");
    addB ("bypass", "Bypass", false);

    return { p.begin(), p.end() };
}

// ------------------------------------------------------------------ lifecycle
VocalChainProcessor::VocalChainProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

bool VocalChainProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && l.getMainInputChannelSet()  == juce::AudioChannelSet::stereo();
}

void VocalChainProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    for (int c = 0; c < 2; ++c)
    {
        pitch[c].prepare (sr);
        chorus[c].prepare ((int) (sr * 0.05));
        flange[c].prepare ((int) (sr * 0.02));
        dbl[c].prepare ((int) (sr * 0.06));
        dly[c].prepare ((int) (sr * 3.2));
        for (auto* f : { &darkF[c], &lowCutF[c], &eqLow[c], &eqMid[c], &eqAir[c], &dsHP[c], &phHP[c],
                         &phLP[c], &rvHP[c], &rvLP[c], &dlHP[c], &dlLP[c] })
            f->reset();
    }
    det.prepare (sr);
    comp.gr = par.gr = 0; gateGr = dsGr = 0; tuneShift = tuneTarget = blend = 0;
    reverb.setSampleRate (sr); reverb.reset();
    rvL.assign ((size_t) samplesPerBlock + 16, 0.f);
    rvR.assign ((size_t) samplesPerBlock + 16, 0.f);
    setLatencySamples ((int) pitch[0].latency());
    inG = dbToLin (apvts.getRawParameterValue ("inGain")->load());
    outG = dbToLin (apvts.getRawParameterValue ("outGain")->load());
}

float VocalChainProcessor::computeShift (float freq, int key, int scale) const
{
    static const bool maj[12] = { 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1 };
    static const bool mnr[12] = { 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 0 };
    const float midi = 69.f + 12.f * std::log2 (freq / 440.f);
    const int base = (int) std::lround (midi);
    float best = 1e9f; int bn = base;
    for (int d = -6; d <= 6; ++d)
    {
        const int note = base + d;
        const int pc = ((note - key) % 12 + 12) % 12;
        const bool ok = scale == 2 || (scale == 0 ? maj[pc] : mnr[pc]);
        if (!ok) continue;
        const float dist = std::abs (midi - (float) note);
        if (dist < best) { best = dist; bn = note; }
    }
    return std::clamp ((float) bn - midi, -6.f, 6.f);
}

// ------------------------------------------------------------------ processing
void VocalChainProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || n == 0) return;
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);

    auto P = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    const float inT = dbToLin (P ("inGain")), outT = dbToLin (P ("outGain"));
    float inPeak = 0, outPeak = 0;

    if (P ("bypass") > 0.5f)
    {
        for (int i = 0; i < n; ++i) inPeak = std::max (inPeak, std::max (std::abs (L[i]), std::abs (R[i])));
        inMeter.store (std::max (inMeter.load(), inPeak)); outMeter.store (std::max (outMeter.load(), inPeak));
        grComp.store (0.f); grDeess.store (0.f);
        return;
    }

    // ---- read parameters
    const bool  tuneOn = P ("tuneOn") > 0.5f;
    const int   key = (int) P ("key"), scale = (int) P ("scale");
    const float speedMs = P ("tuneSpeed"), shiftSt = P ("shift"), pMix = P ("pitchMix") * 0.01f;
    const float dark = P ("darkVoice"), warm = P ("warmth");
    const bool  lcOn = P ("lowCutOn") > 0.5f;
    const int   cMode = (int) P ("compMode");
    const float cAmt = P ("compAmt") * 0.01f, parDb = P ("parallel"), gateThr = P ("gate");
    const float dsThr = P ("dsThresh");
    const float fxDrive = P ("fxDrive") * 0.01f, fxPhone = P ("fxPhone") * 0.01f, fxChorus = P ("fxChorus") * 0.01f,
                fxFlange = P ("fxFlanger") * 0.01f, fxDbl = P ("fxDoubler") * 0.01f;
    const float revAmt = P ("revAmt") * 0.01f, dlyAmt = P ("dlyAmt") * 0.01f;
    const float dlyFb = P ("dlyFb") * 0.01f;
    const bool  ping = P ("dlyPing") > 0.5f, slap = P ("dlySlap") > 0.5f;

    // ---- filters
    for (int c = 0; c < 2; ++c)
    {
        darkF[c].setup (Biquad::HighShelf, sr, 5000.f, 0.7f, dark);
        lowCutF[c].setup (Biquad::HP, sr, P ("lowCutFreq"), 0.707f);
        eqLow[c].setup (Biquad::LowShelf, sr, 120.f, 0.7f, P ("eqLow"));
        eqMid[c].setup (Biquad::Peak, sr, 2500.f, 0.8f, P ("eqMid"));
        eqAir[c].setup (Biquad::HighShelf, sr, 10000.f, 0.7f, P ("eqAir"));
        dsHP[c].setup (Biquad::HP, sr, P ("dsFreq"), 0.707f);
        phHP[c].setup (Biquad::HP, sr, 380.f, 0.9f);
        phLP[c].setup (Biquad::LP, sr, 3200.f, 0.9f);
        rvHP[c].setup (Biquad::HP, sr, P ("revLow"), 0.707f);
        rvLP[c].setup (Biquad::LP, sr, P ("revHigh"), 0.707f);
        dlHP[c].setup (Biquad::HP, sr, P ("dlyLow"), 0.707f);
        dlLP[c].setup (Biquad::LP, sr, P ("dlyHigh"), 0.707f);
    }

    // ---- compressor settings
    float aA, aR, ratio, knee;
    switch (cMode)
    {
        case 0:  aA = tc (0.4f, sr);  aR = tc (50.f, sr);  ratio = 8.f; knee = 2.f;  break;   // FET
        case 1:  aA = tc (12.f, sr);  aR = tc (250.f, sr); ratio = 3.f; knee = 10.f; break;   // OPTO
        default: aA = tc (4.f, sr);   aR = tc (120.f, sr); ratio = 4.f; knee = 6.f;  break;   // SMART (program-dependent release)
    }
    const float cThr = -28.f * cAmt, cMakeup = dbToLin (-cThr * 0.32f);
    const float pA = tc (2.f, sr), pR = tc (80.f, sr);
    const float gOpen = tc (1.f, sr), gClose = tc (90.f, sr);
    const float dsA = tc (0.5f, sr), dsR = tc (40.f, sr);

    // ---- tuning / delay timing
    const float tuneCoef = 1.f - std::exp (-1.f / (speedMs * 0.001f * (float) sr));
    double bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm()) if (*b > 20.0) bpm = *b;
    static const float beats[] = { 1.f, 0.5f, 0.25f, 2.f, 0.75f, 1.5f };
    float dSampL = (float) (beats[(int) P ("dlyTime")] * 60.0 / bpm * sr), dSampR = dSampL;
    dSampL = std::min (dSampL, (float) (sr * 3.0));
    dSampR = dSampL;
    float fb = dlyFb;
    if (slap) { dSampL = (float) (0.085 * sr); dSampR = (float) (0.105 * sr); fb = 0.f; }

    if ((int) rvL.size() < n) { rvL.resize ((size_t) n); rvR.resize ((size_t) n); }

    const float twoPi = 2.f * kPi;

    for (int i = 0; i < n; ++i)
    {
        inG += 0.002f * (inT - inG);
        float x[2] = { L[i] * inG, R[i] * inG };
        inPeak = std::max (inPeak, std::max (std::abs (x[0]), std::abs (x[1])));

        // ---------- vocal tune + pitch
        det.push (0.5f * (x[0] + x[1]));
        if (det.fresh)
        {
            det.fresh = false;
            tuneTarget = (tuneOn && det.clarity > 0.85f && det.freq > 65.f && det.freq < 900.f)
                       ? computeShift (det.freq, key, scale) : 0.f;
        }
        tuneShift += tuneCoef * (tuneTarget - tuneShift);
        const float totalSt = tuneShift + shiftSt;
        blend += 0.004f * ((std::abs (totalSt) > 0.02f ? 1.f : 0.f) - blend);
        const float ratioP = std::exp2 (totalSt / 12.f);
        for (int c = 0; c < 2; ++c)
        {
            pitch[c].push (x[c]);
            const float d = pitch[c].dry();
            if (blend > 0.0005f) { const float w = pitch[c].shift (ratioP); x[c] = d + (w - d) * blend * pMix; }
            else x[c] = d;
            x[c] = darkF[c].process (x[c]);
        }

        // ---------- preamp warmth
        if (warm > 0.05f)
        {
            const float d = dbToLin (warm), bias = 0.2f, tb = std::tanh (bias);
            for (int c = 0; c < 2; ++c) x[c] = (std::tanh (d * x[c] + bias) - tb) / d;
        }

        // ---------- EQ
        for (int c = 0; c < 2; ++c)
        {
            if (lcOn) x[c] = lowCutF[c].process (x[c]);
            x[c] = eqLow[c].process (x[c]);
            x[c] = eqMid[c].process (x[c]);
            x[c] = eqAir[c].process (x[c]);
        }

        // ---------- gate
        if (gateThr > -79.f)
        {
            const float lv = linToDb (std::max (std::abs (x[0]), std::abs (x[1])));
            const float tgt = lv < gateThr ? std::max (-50.f, (lv - gateThr) * 2.f) : 0.f;
            const float co = tgt > gateGr ? gOpen : gClose;
            gateGr = co * gateGr + (1.f - co) * tgt;
            const float g = dbToLin (gateGr);
            x[0] *= g; x[1] *= g;
        }
        else gateGr = 0;

        // ---------- compressor (+ parallel)
        {
            const float pre[2] = { x[0], x[1] };
            const float lvl = std::max (std::abs (pre[0]), std::abs (pre[1]));
            if (cAmt > 0.002f)
            {
                const float rel = cMode == 2 ? tc (60.f + 240.f * std::clamp (-comp.gr / 12.f, 0.f, 1.f), sr) : aR;
                const float g = comp.process (lvl, cThr, ratio, knee, aA, rel) * cMakeup;
                x[0] *= g; x[1] *= g;
            }
            else comp.gr = 0;
            if (parDb > -59.5f)
            {
                const float pg = par.process (lvl, -30.f, 10.f, 6.f, pA, pR) * dbToLin (12.f + parDb);
                x[0] += pre[0] * pg; x[1] += pre[1] * pg;
            }
        }

        // ---------- de-esser
        {
            float hp[2] = { dsHP[0].process (x[0]), dsHP[1].process (x[1]) };
            if (dsThr < -0.1f)
            {
                const float lv = linToDb (std::max (std::abs (hp[0]), std::abs (hp[1])));
                const float tgt = lv > dsThr ? -std::min (18.f, (lv - dsThr) * 0.8f) : 0.f;
                const float co = tgt < dsGr ? dsA : dsR;
                dsGr = co * dsGr + (1.f - co) * tgt;
                const float g = dbToLin (dsGr);
                for (int c = 0; c < 2; ++c) x[c] = x[c] - hp[c] + hp[c] * g;
            }
            else dsGr = 0;
        }

        // ---------- FX chain: drive > phone > chorus > flanger > doubler
        if (fxDrive > 0.001f)
        {
            const float g = 1.f + 15.f * fxDrive, nrm = std::tanh (g);
            for (int c = 0; c < 2; ++c) x[c] = x[c] * (1.f - fxDrive) + (std::tanh (g * x[c]) / nrm) * fxDrive;
        }
        for (int c = 0; c < 2; ++c)
        {
            const float ph = phLP[c].process (phHP[c].process (x[c]));   // always run to keep filter state
            if (fxPhone > 0.001f) x[c] += fxPhone * (ph - x[c]);
        }
        chPh += 0.8f / (float) sr;  if (chPh >= 1.f) chPh -= 1.f;
        flPh += 0.25f / (float) sr; if (flPh >= 1.f) flPh -= 1.f;
        dbPh += 0.35f / (float) sr; if (dbPh >= 1.f) dbPh -= 1.f;
        for (int c = 0; c < 2; ++c)
        {
            const float off = c == 0 ? 0.f : 0.25f;
            // chorus
            chorus[c].push (x[c]);
            if (fxChorus > 0.001f)
            {
                const float d = (float) sr * 0.001f * (12.f + 4.f * std::sin (twoPi * (chPh + off)));
                x[c] += fxChorus * 0.7f * chorus[c].read (d);
            }
            // flanger
            if (fxFlange > 0.001f)
            {
                const float d = (float) sr * 0.001f * (2.f + 1.5f * std::sin (twoPi * (flPh + off)));
                const float w = flange[c].read (d);
                flange[c].push (x[c] + 0.5f * w);
                x[c] += fxFlange * w;
            }
            else flange[c].push (x[c]);
            // doubler
            dbl[c].push (x[c]);
            if (fxDbl > 0.001f)
            {
                const float m = std::sin (twoPi * dbPh * (c == 0 ? 1.f : 1.3f));
                const float d1 = (float) sr * 0.001f * ((c == 0 ? 17.f : 25.f) + 1.5f * m);
                const float d2 = (float) sr * 0.001f * ((c == 0 ? 31.f : 22.f) - 1.2f * m);
                x[c] += fxDbl * 0.5f * (dbl[c].read (d1) + dbl[c].read (d2));
            }
        }

        // ---------- reverb send (post FX, pre delay)
        rvL[(size_t) i] = x[0]; rvR[(size_t) i] = x[1];

        // ---------- delay
        {
            float dl = dlLP[0].process (dlHP[0].process (dly[0].read (std::max (1.f, dSampL))));
            float dr = dlLP[1].process (dlHP[1].process (dly[1].read (std::max (1.f, dSampR))));
            if (ping && !slap)
            {
                const float in = 0.5f * (x[0] + x[1]);
                dly[0].push (in + fb * dr);
                dly[1].push (fb * dl);
            }
            else { dly[0].push (x[0] + fb * dl); dly[1].push (x[1] + fb * dr); }
            x[0] += dlyAmt * dl; x[1] += dlyAmt * dr;
        }

        L[i] = x[0]; R[i] = x[1];
    }

    // ---- reverb
    {
        juce::Reverb::Parameters rp;
        const int t = (int) P ("revType");
        rp.roomSize = t == 0 ? 0.88f : (t == 1 ? 0.65f : 0.35f);
        rp.damping  = t == 0 ? 0.35f : (t == 1 ? 0.15f : 0.55f);
        rp.width = 1.f; rp.wetLevel = 0.33f; rp.dryLevel = 0.f; rp.freezeMode = 0.f;
        reverb.setParameters (rp);
        reverb.processStereo (rvL.data(), rvR.data(), n);
    }

    // ---- reverb mix + output
    for (int i = 0; i < n; ++i)
    {
        outG += 0.002f * (outT - outG);
        const float wl = rvLP[0].process (rvHP[0].process (rvL[(size_t) i]));
        const float wr = rvLP[1].process (rvHP[1].process (rvR[(size_t) i]));
        L[i] = (L[i] + revAmt * wl) * outG;
        R[i] = (R[i] + revAmt * wr) * outG;
        outPeak = std::max (outPeak, std::max (std::abs (L[i]), std::abs (R[i])));
    }

    inMeter.store (std::max (inMeter.load(), inPeak));
    outMeter.store (std::max (outMeter.load(), outPeak));
    grComp.store (comp.gr);
    grDeess.store (dsGr);
}

void VocalChainProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}
void VocalChainProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* VocalChainProcessor::createEditor() { return new VocalChainEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VocalChainProcessor(); }

// ------------------------------------------------------------------ presets
static juce::File presetDir()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("VoixDoree").getChildFile ("Presets");
    d.createDirectory();
    return d;
}
static juce::File presetFile (const juce::String& name)
{
    return presetDir().getChildFile (juce::File::createLegalFileName (name) + ".xml");
}

juce::StringArray VocalChainProcessor::userPresetNames() const
{
    juce::StringArray names;
    for (auto& f : presetDir().findChildFiles (juce::File::findFiles, false, "*.xml"))
        names.add (f.getFileNameWithoutExtension());
    names.sort (true);
    return names;
}
bool VocalChainProcessor::isUserPreset (const juce::String& name) const { return presetFile (name).existsAsFile(); }

bool VocalChainProcessor::saveUserPreset (const juce::String& name)
{
    juce::XmlElement xml ("Preset");
    xml.setAttribute ("name", name);
    for (auto* p : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p))
        {
            auto* e = xml.createNewChildElement ("P");
            e->setAttribute ("id", r->paramID);
            e->setAttribute ("v", (double) r->convertFrom0to1 (r->getValue()));
        }
    if (! xml.writeTo (presetFile (name))) return false;
    apvts.state.setProperty ("preset", name, nullptr);
    return true;
}
bool VocalChainProcessor::deleteUserPreset (const juce::String& name) { return presetFile (name).deleteFile(); }

bool VocalChainProcessor::applyPreset (const juce::String& name)
{
    auto setParam = [this] (const juce::String& id, float v)
    {
        if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v));
    };
    for (auto& fp : voixdoree::factoryPresets())
        if (name == fp.name)
        {
            for (auto* p : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p))
                r->setValueNotifyingHost (r->getDefaultValue());
            for (auto& pv : fp.v) setParam (pv.id, pv.v);
            apvts.state.setProperty ("preset", name, nullptr);
            return true;
        }
    auto f = presetFile (name);
    if (f.existsAsFile())
        if (auto xml = juce::XmlDocument::parse (f))
        {
            for (auto* e : xml->getChildIterator()) setParam (e->getStringAttribute ("id"), (float) e->getDoubleAttribute ("v"));
            apvts.state.setProperty ("preset", name, nullptr);
            return true;
        }
    return false;
}
