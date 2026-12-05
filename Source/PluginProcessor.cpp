#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>
#include <sstream>

PrakashPagalAudioProcessor::PrakashPagalAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("MIDI Out", juce::AudioChannelSet::mono(), false))
{
    initDefaultTracks();
    generateNewSong(IndianClassical);
}

void PrakashPagalAudioProcessor::initDefaultTracks()
{
    tracks[0] = { "Melody",         "Bandish / Mukhda Lead",  "Flute, Bansuri, Violin, Synth Lead", true,  false, false, true,  1, 1 };
    tracks[1] = { "Chords",         "Tanpura / Harmonic Bed", "Harmonium, Pad Synth, Rhodes, Guitar", true, false, false, false, 2, 1 };
    tracks[2] = { "Bass Line",      "Sa-Pa / Groove Bass",    "Sub Bass, Synth Bass, Fretless Bass", true, false, false, false, 3, 1 };
    tracks[3] = { "Pad",            "Atmospheric Drone",      "Warm Pad, Strings Ensemble, Drone",   true, false, false, false, 4, 1 };
    tracks[4] = { "Rhythm",         "Taal / Dhol-Tasa Pulse", "Sambalpuri Dhol, Nissan, Tasa, 808", true, false, false, false, 5, 1 };
    tracks[5] = { "Vocal Guide",    "Swar / Hook Line",       "Lead Vocal Guide, Sitar/Sarangi",     true, false, false, false, 6, 1 };
    tracks[6] = { "Counter-Melody", "Alankar / Arp Fill",     "Santoor, Plucked Synth, Bell Arp",    true, false, false, false, 7, 1 };
    tracks[7] = { "Taal / Groove",  "Theka / Accent Grid",    "Tabla, Ghungroo, Percussion Loop",    true, false, false, false, 8, 1 };
    tracks[8] = { "Lead / Arp Fill","Taan / Motif Accent",    "Lead Synth, Pluck Arp, Brass Hit",    true, false, false, false, 9, 1 };
}

const char* PrakashPagalAudioProcessor::getGenreName(GenreType g)
{
    switch (g)
    {
        case IndianClassical:   return "Indian Classical";
        case SambalpuriVintage: return "Sambalpuri Vintage";
        case SambalpuriModern:  return "Sambalpuri Modern";
        case Pop:               return "Pop";
        case HipHop:            return "Hip-Hop";
        default:                return "Custom";
    }
}

const char* PrakashPagalAudioProcessor::getScaleName(ScalePreset s)
{
    switch (s)
    {
        case RagaBhairav:              return "Raga Bhairav";
        case RagaYaman:                return "Raga Yaman";
        case RagaBhoopali:             return "Raga Bhoopali";
        case RagaTodi:                 return "Raga Todi";
        case RagaDarbari:              return "Raga Darbari Kanada";
        case SambalpuriDalkhaiScale:   return "Sambalpuri Dalkhai";
        case SambalpuriRasarkeliScale: return "Sambalpuri Rasarkeli";
        case MajorScale:               return "Major";
        case NaturalMinorScale:        return "Natural Minor";
        default:                       return "Scale";
    }
}

const char* PrakashPagalAudioProcessor::getTaalName(TaalType t)
{
    switch (t)
    {
        case Keherwa8:      return "Keherwa (8-Beat)";
        case Dadra6:        return "Dadra (6-Beat)";
        case Jhaptal10:     return "Jhaptal (10-Beat)";
        case SambalpuriLaya:return "Sambalpuri Laya";
        default:            return "Taal";
    }
}

const char* PrakashPagalAudioProcessor::getSectionName(int s)
{
    switch (s)
    {
        case 0:  return "Intro";
        case 1:  return "Verse";
        case 2:  return "Chorus";
        case 3:  return "Bridge";
        case 4:  return "Outro";
        default: return "Section";
    }
}

double PrakashPagalAudioProcessor::getSectionLengthBeats(int s)
{
    return (s == 2) ? 16.0 : 8.0;
}

std::vector<int> PrakashPagalAudioProcessor::getScaleIntervals(ScalePreset s) const
{
    switch (s)
    {
        case RagaBhairav:              return { 0, 1, 4, 5, 7, 8, 11 };
        case RagaYaman:                return { 0, 2, 4, 6, 7, 9, 11 };
        case RagaBhoopali:             return { 0, 2, 4, 7, 9 };
        case RagaTodi:                 return { 0, 1, 3, 6, 7, 8, 11 };
        case RagaDarbari:              return { 0, 2, 3, 7, 8, 9, 10 };
        case SambalpuriDalkhaiScale:   return { 0, 2, 5, 7, 9, 12 };
        case SambalpuriRasarkeliScale: return { 0, 2, 4, 5, 7, 9, 10 };
        case MajorScale:               return { 0, 2, 4, 5, 7, 9, 11 };
        case NaturalMinorScale:        return { 0, 2, 3, 5, 7, 8, 10 };
        default:                       return { 0, 2, 4, 5, 7, 9, 11 };
    }
}

int PrakashPagalAudioProcessor::pickWeightedDegree(
    ScalePreset s, int sectionIdx, const std::vector<int>& intervals, std::mt19937& rng) const
{
    if (intervals.empty()) return 0;

    std::vector<double> weights(intervals.size(), 1.0);
    for (size_t i = 0; i < intervals.size(); ++i)
    {
        int semitone = intervals[i] % 12;
        if (semitone == 0) weights[i] += (sectionIdx == 2 || sectionIdx == 4) ? 2.2 : 1.3;
        if (semitone == 7) weights[i] += 1.6;
        if (s == RagaYaman && semitone == 6) weights[i] += 1.5;
        if (s == RagaBhairav && (semitone == 1 || semitone == 8)) weights[i] += 1.4;
    }

    std::discrete_distribution<int> dist(weights.begin(), weights.end());
    return intervals[static_cast<size_t>(dist(rng))];
}

void PrakashPagalAudioProcessor::generateSectionPatternForTrack(
    int trackIdx, int sectionIdx, GenreType genre, const std::vector<int>& intervals, std::mt19937& rng)
{
    auto& notes = tracks[trackIdx].sectionNotes[sectionIdx];
    notes.clear();
    if (intervals.empty()) return;

    std::uniform_int_distribution<int> velDist(84, 118);
    std::uniform_real_distribution<double> jitterDist(-0.04, 0.04);

    const double sectionBeats = getSectionLengthBeats(sectionIdx);
    double step = 0.5;
    if (trackIdx == 1 || trackIdx == 3) step = 2.0;
    if (trackIdx == 4 || trackIdx == 7) step = 0.25;
    if (trackIdx == 8) step = 0.5;

    const auto taal = static_cast<TaalType>(currentTaal);

    if (trackIdx == 4 || trackIdx == 7)
    {
        double gridStep = (taal == Dadra6) ? 0.5 : 0.25;
        for (double b = 0.0; b < sectionBeats; b += gridStep)
        {
            bool accent = false;
            if (taal == Keherwa8)
                accent = (std::fmod(b, 4.0) < 0.01) || (std::fmod(b, 2.0) < 0.01 && trackIdx == 4);
            else if (taal == Dadra6)
                accent = (std::fmod(b, 3.0) < 0.01) || (std::fmod(b, 1.5) < 0.01);
            else if (taal == Jhaptal10)
                accent = (std::fmod(b, 2.5) < 0.01) || (std::fmod(b, 1.0) < 0.01);
            else
                accent = (std::fmod(b, 3.0) < 0.01) || (std::fmod(b, 4.0) < 0.01) || (std::fmod(b, 1.5) < 0.01);

            int deg = pickWeightedDegree(static_cast<ScalePreset>(currentScale), sectionIdx, intervals, rng);
            int n = rootMidiNote - 12 + (accent ? 0 : deg);
            double startB = std::max(0.0, b + jitterDist(rng) * humanizeAmount);
            double lenB = std::min(gridStep * 0.9, std::max(0.08, sectionBeats - startB - 0.02));
            if (lenB > 0.05)
                notes.push_back({ juce::jlimit(24, 108, n), accent ? 122 : 88, startB, lenB });
        }
        return;
    }

    for (double b = 0.0; b < sectionBeats; b += step)
    {
        int deg = pickWeightedDegree(static_cast<ScalePreset>(currentScale), sectionIdx, intervals, rng);
        int octaveShift = 0;

        if (trackIdx == 2)
        {
            deg = (static_cast<int>(b) % 4 == 0) ? 0 : intervals[std::min<size_t>(intervals.size() - 1, 2)];
            octaveShift = -24;
        }
        else if (trackIdx == 1 || trackIdx == 3)
        {
            octaveShift = -12;
            int rootN = juce::jlimit(36, 96, rootMidiNote + octaveShift + deg);
            double lenB = std::min(step * 0.95, std::max(0.1, sectionBeats - b - 0.02));
            if (lenB > 0.05)
            {
                notes.push_back({ rootN, 86, b, lenB });
                notes.push_back({ juce::jlimit(36, 96, rootN + 7), 78, b, lenB });
            }
            continue;
        }
        else if (trackIdx == 0 || trackIdx == 5)
        {
            octaveShift = (sectionIdx == 2) ? 12 : 0;
        }
        else if (trackIdx == 6 || trackIdx == 8)
        {
            octaveShift = 12;
        }

        double startB = std::max(0.0, b + jitterDist(rng) * humanizeAmount);
        double lenB = std::min(step * 0.85, std::max(0.08, sectionBeats - startB - 0.02));
        if (lenB > 0.05)
        {
            int finalNote = juce::jlimit(24, 108, rootMidiNote + octaveShift + deg);
            notes.push_back({ finalNote, velDist(rng), startB, lenB });
        }
    }
}

void PrakashPagalAudioProcessor::generateNewSong(GenreType genre)
{
    currentGenre = static_cast<int>(genre);
    seedCounter += 1337;
    std::mt19937 rng(seedCounter);

    if (scaleSyncEnabled)
    {
        if (genre == IndianClassical)       { currentScale = RagaYaman;               currentTaal = Keherwa8; }
        else if (genre == SambalpuriVintage) { currentScale = SambalpuriDalkhaiScale;  currentTaal = SambalpuriLaya; }
        else if (genre == SambalpuriModern)  { currentScale = SambalpuriRasarkeliScale;currentTaal = SambalpuriLaya; }
        else if (genre == Pop)               { currentScale = MajorScale;              currentTaal = Keherwa8; }
        else if (genre == HipHop)            { currentScale = NaturalMinorScale;       currentTaal = Dadra6; }
    }

    if (!bpmSyncEnabled)
    {
        if (genre == IndianClassical)       currentBpm = 88.0;
        else if (genre == SambalpuriVintage) currentBpm = 112.0;
        else if (genre == SambalpuriModern)  currentBpm = 126.0;
        else if (genre == Pop)               currentBpm = 118.0;
        else if (genre == HipHop)            currentBpm = 94.0;
    }

    const auto intervals = getScaleIntervals(static_cast<ScalePreset>(currentScale));

    for (int t = 0; t < kNumTracks; ++t)
    {
        if (!tracks[t].enabled) continue;

        tracks[t].generatedTag = std::string(getGenreName(genre)) + " | " + getScaleName(static_cast<ScalePreset>(currentScale));
        for (int s = 0; s < kNumSections; ++s)
        {
            generateSectionPatternForTrack(t, s, genre, intervals, rng);
        }
    }
}

void PrakashPagalAudioProcessor::applyPresetByName(const std::string& presetName)
{
    if (presetName.find("Sambalpuri Vintage") != std::string::npos)
        generateNewSong(SambalpuriVintage);
    else if (presetName.find("Sambalpuri Modern") != std::string::npos)
        generateNewSong(SambalpuriModern);
    else if (presetName.find("Classical") != std::string::npos || presetName.find("Raga") != std::string::npos)
        generateNewSong(IndianClassical);
    else if (presetName.find("Hip-Hop") != std::string::npos)
        generateNewSong(HipHop);
    else
        generateNewSong(Pop);
}

juce::String PrakashPagalAudioProcessor::buildClipboardStringForTracks(
    const std::vector<int>& trackIndices, int sectionIndex, bool copyAllSections) const
{
    std::ostringstream oss;
    oss << "Pr@k@sh-P@g@l MIDI v3 | Genre: " << getGenreName(static_cast<GenreType>(currentGenre))
        << " | Scale: " << getScaleName(static_cast<ScalePreset>(currentScale))
        << " | Taal: " << getTaalName(static_cast<TaalType>(currentTaal)) << "\n";

    int startS = copyAllSections ? 0 : juce::jlimit(0, kNumSections - 1, sectionIndex);
    int endS = copyAllSections ? (kNumSections - 1) : juce::jlimit(0, kNumSections - 1, sectionIndex);

    for (int tIdx : trackIndices)
    {
        if (tIdx < 0 || tIdx >= kNumTracks) continue;
        oss << "=== Track " << (tIdx + 1) << ": " << tracks[tIdx].name << " (FL Ch " << tracks[tIdx].midiChannel << ") ===\n";

        for (int s = startS; s <= endS; ++s)
        {
            oss << "  [" << getSectionName(s) << "] ";
            for (const auto& ev : tracks[tIdx].sectionNotes[s])
            {
                oss << "(n:" << ev.noteNumber << ",v:" << ev.velocity << ",b:" << ev.startBeat << ",l:" << ev.lengthBeats << ") ";
            }
            oss << "\n";
        }
    }
    return juce::String(oss.str());
}

void PrakashPagalAudioProcessor::copyTrackSectionToClipboard(int trackIndex, int sectionIndex, bool copyAllSections)
{
    if (trackIndex < 0 || trackIndex >= kNumTracks) return;
    juce::SystemClipboard::copyTextToClipboard(buildClipboardStringForTracks({ trackIndex }, sectionIndex, copyAllSections));
}

void PrakashPagalAudioProcessor::copySelectedTracksToClipboard(int sectionIndex, bool copyAllSections)
{
    std::vector<int> selectedIndices;
    for (int t = 0; t < kNumTracks; ++t)
    {
        if (tracks[t].selected)
            selectedIndices.push_back(t);
    }
    if (selectedIndices.empty())
        selectedIndices.push_back(0);

    juce::SystemClipboard::copyTextToClipboard(buildClipboardStringForTracks(selectedIndices, sectionIndex, copyAllSections));
}

bool PrakashPagalAudioProcessor::exportMidiFile(
    const juce::File& targetFile, int sectionIndex, bool exportAllSections, bool onlySelectedTracks) const
{
    const int ticksPerQuarter = 960;
    juce::MidiFile midiFile;
    midiFile.setTicksPerQuarterNote(ticksPerQuarter);

    int startS = exportAllSections ? 0 : juce::jlimit(0, kNumSections - 1, sectionIndex);
    int endS = exportAllSections ? (kNumSections - 1) : juce::jlimit(0, kNumSections - 1, sectionIndex);

    for (int t = 0; t < kNumTracks; ++t)
    {
        if (onlySelectedTracks && !tracks[t].selected) continue;

        juce::MidiMessageSequence seq;
        double sectionOffsetBeats = 0.0;

        for (int s = startS; s <= endS; ++s)
        {
            for (const auto& ev : tracks[t].sectionNotes[s])
            {
                double startTick = (sectionOffsetBeats + ev.startBeat) * ticksPerQuarter;
                double endTick = std::max(startTick + 12.0, (sectionOffsetBeats + ev.startBeat + ev.lengthBeats) * ticksPerQuarter);

                seq.addEvent(juce::MidiMessage::noteOn(tracks[t].midiChannel, ev.noteNumber, static_cast<juce::uint8>(ev.velocity)), startTick);
                seq.addEvent(juce::MidiMessage::noteOff(tracks[t].midiChannel, ev.noteNumber), endTick);
            }
            sectionOffsetBeats += getSectionLengthBeats(s);
        }
juce::MidiMessageSequence sortedSeq;
        for (int i = 0; i < seq.getNumEvents(); ++i)
            if (auto* holder = seq.getEventPointer(i))
                sortedSeq.addEvent(holder->message);
        sortedSeq.updateMatchedPairs();
        seq = sortedSeq;
        midiFile.addTrack(seq);
    }

    std::unique_ptr<juce::FileOutputStream> outStream(targetFile.createOutputStream());
    if (outStream == nullptr || !outStream->openedOk())
        return false;

    return midiFile.writeTo(*outStream);
}

void PrakashPagalAudioProcessor::flushActiveNotes(juce::MidiBuffer& midiMessages, int sampleOffset)
{
    int safeOffset = juce::jlimit(0, std::max(0, midiMessages.getLastEventTime()), sampleOffset);
    for (const auto& pair : activeNotes)
    {
        midiMessages.addEvent(juce::MidiMessage::noteOff(pair.first, pair.second), safeOffset);
    }
    activeNotes.clear();
}

void PrakashPagalAudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = std::max(1.0, sampleRate);
    fallbackBeatClock = 0.0;
    wasPlayingLastBlock = false;
    lastEndBeat = 0.0;
    activeNotes.clear();
}

void PrakashPagalAudioProcessor::releaseResources()
{
    activeNotes.clear();
}

void PrakashPagalAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    const int numSamples = buffer.getNumSamples();
    buffer.clear();
    midiMessages.clear();

    double blockStartBeat = fallbackBeatClock;
    bool hostIsPlaying = false;

    if (auto* playHead = getPlayHead())
    {
        if (auto pos = playHead->getPosition())
        {
            if (bpmSyncEnabled && pos->getBpm().hasValue())
                currentBpm = *pos->getBpm();

            if (pos->getPpqPosition().hasValue())
                blockStartBeat = *pos->getPpqPosition();

            hostIsPlaying = pos->getIsPlaying();
        }
    }

    if ((!hostIsPlaying && wasPlayingLastBlock) ||
        (hostIsPlaying && wasPlayingLastBlock && std::abs(blockStartBeat - lastEndBeat) > 0.25))
    {
        flushActiveNotes(midiMessages, 0);
    }

    const double safeBpm = std::max(20.0, currentBpm);
    const double beatsPerSecond = safeBpm / 60.0;
    const double blockDurationBeats = (numSamples / currentSampleRate) * beatsPerSecond;
    const double blockEndBeat = blockStartBeat + blockDurationBeats;

    if (!hostIsPlaying)
        fallbackBeatClock += blockDurationBeats;

    const double loopLength = getSectionLengthBeats(activeSection);
    if (loopLength <= 0.0)
    {
        wasPlayingLastBlock = hostIsPlaying;
        lastEndBeat = blockEndBeat;
        return;
    }

    bool anySolo = false;
    for (const auto& tr : tracks)
        if (tr.solo) { anySolo = true; break; }

    const long long startCycle = static_cast<long long>(std::floor(blockStartBeat / loopLength));
    const long long endCycle = static_cast<long long>(std::floor(blockEndBeat / loopLength));

    for (long long cycle = startCycle; cycle <= endCycle; ++cycle)
    {
        const double cycleOriginBeat = static_cast<double>(cycle) * loopLength;

        for (int t = 0; t < kNumTracks; ++t)
        {
            const auto& tr = tracks[t];
            bool trackAudible = tr.enabled && !tr.mute && (!anySolo || tr.solo);

            if (!trackAudible)
            {
                std::vector<std::pair<int, int>> toRemove;
                for (const auto& an : activeNotes)
                {
                    if (an.first == tr.midiChannel)
                    {
                        midiMessages.addEvent(juce::MidiMessage::noteOff(an.first, an.second), 0);
                        toRemove.push_back(an);
                    }
                }
                for (const auto& rm : toRemove) activeNotes.erase(rm);
                continue;
            }

            for (const auto& n : tr.sectionNotes[activeSection])
            {
                const double noteOnBeat = cycleOriginBeat + n.startBeat;
                const double noteOffBeat = std::min(cycleOriginBeat + loopLength - 0.01, noteOnBeat + std::max(0.05, n.lengthBeats));

                if (noteOnBeat >= blockStartBeat && noteOnBeat < blockEndBeat)
                {
                    int sampleOffset = juce::jlimit(0, std::max(0, numSamples - 1),
                        static_cast<int>(((noteOnBeat - blockStartBeat) / beatsPerSecond) * currentSampleRate));
                    midiMessages.addEvent(
                        juce::MidiMessage::noteOn(tr.midiChannel, n.noteNumber, static_cast<juce::uint8>(n.velocity)),
                        sampleOffset);
                    activeNotes.insert({ tr.midiChannel, n.noteNumber });
                }

                if (noteOffBeat >= blockStartBeat && noteOffBeat < blockEndBeat)
                {
                    int sampleOffset = juce::jlimit(0, std::max(0, numSamples - 1),
                        static_cast<int>(((noteOffBeat - blockStartBeat) / beatsPerSecond) * currentSampleRate));
                    midiMessages.addEvent(
                        juce::MidiMessage::noteOff(tr.midiChannel, n.noteNumber),
                        sampleOffset);
                    activeNotes.erase({ tr.midiChannel, n.noteNumber });
                }
            }
        }
    }

    wasPlayingLastBlock = hostIsPlaying;
    lastEndBeat = blockEndBeat;
}

void PrakashPagalAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    juce::ValueTree state("PrakashPagalStateV3");
    state.setProperty("genre", currentGenre, nullptr);
    state.setProperty("scale", currentScale, nullptr);
    state.setProperty("taal", currentTaal, nullptr);
    state.setProperty("bpm", currentBpm, nullptr);
    state.setProperty("humanize", humanizeAmount, nullptr);
    state.setProperty("bpmSync", bpmSyncEnabled, nullptr);
    state.setProperty("scaleSync", scaleSyncEnabled, nullptr);
    state.setProperty("uiScale", uiScaleFactor, nullptr);

    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void PrakashPagalAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr)
    {
        auto state = juce::ValueTree::fromXml(*xmlState);
        currentGenre = state.getProperty("genre", 0);
        currentScale = state.getProperty("scale", 0);
        currentTaal = state.getProperty("taal", 0);
        currentBpm = state.getProperty("bpm", 120.0);
        humanizeAmount = state.getProperty("humanize", 0.20f);
        bpmSyncEnabled = state.getProperty("bpmSync", true);
        scaleSyncEnabled = state.getProperty("scaleSync", true);
        uiScaleFactor = state.getProperty("uiScale", 1.0f);
    }
}

juce::AudioProcessorEditor* PrakashPagalAudioProcessor::createEditor()
{
    return new PrakashPagalAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PrakashPagalAudioProcessor();
}
