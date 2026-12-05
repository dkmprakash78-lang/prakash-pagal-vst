#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <vector>
#include <string>
#include <random>
#include <set>
#include <utility>

struct MidiNoteEvent
{
    int noteNumber = 60;
    int velocity = 100;
    double startBeat = 0.0;
    double lengthBeats = 0.5;
};

struct TrackState
{
    std::string name;
    std::string generatedTag;
    std::string suggestedInstruments;
    bool enabled = true;
    bool solo = false;
    bool mute = false;
    bool selected = false;
    int midiChannel = 1;
    int midiPortHint = 1;
    std::array<std::vector<MidiNoteEvent>, 5> sectionNotes;
};

class PrakashPagalAudioProcessor : public juce::AudioProcessor
{
public:
    static constexpr int kNumTracks = 9;
    static constexpr int kNumSections = 5;

    PrakashPagalAudioProcessor();
    ~PrakashPagalAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Pr@k@sh-P@g@l"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return true; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    enum GenreType
    {
        IndianClassical = 0,
        SambalpuriVintage,
        SambalpuriModern,
        Pop,
        HipHop
    };

    enum ScalePreset
    {
        RagaBhairav = 0,
        RagaYaman,
        RagaBhoopali,
        RagaTodi,
        RagaDarbari,
        SambalpuriDalkhaiScale,
        SambalpuriRasarkeliScale,
        MajorScale,
        NaturalMinorScale
    };

    enum TaalType
    {
        Keherwa8 = 0,
        Dadra6,
        Jhaptal10,
        SambalpuriLaya
    };

    void generateNewSong(GenreType genre);
    void applyPresetByName(const std::string& presetName);

    juce::String buildClipboardStringForTracks(const std::vector<int>& trackIndices, int sectionIndex, bool copyAllSections) const;
    void copyTrackSectionToClipboard(int trackIndex, int sectionIndex, bool copyAllSections);
    void copySelectedTracksToClipboard(int sectionIndex, bool copyAllSections);
    bool exportMidiFile(const juce::File& targetFile, int sectionIndex, bool exportAllSections, bool onlySelectedTracks) const;

    std::array<TrackState, kNumTracks> tracks;
    int currentGenre = 0;
    int currentScale = 0;
    int currentTaal = 0;
    int rootMidiNote = 60;
    double currentBpm = 120.0;
    float humanizeAmount = 0.20f;
    bool bpmSyncEnabled = true;
    bool scaleSyncEnabled = true;
    int activeSection = 0;
    float uiScaleFactor = 1.0f;

    static const char* getGenreName(GenreType g);
    static const char* getScaleName(ScalePreset s);
    static const char* getTaalName(TaalType t);
    static const char* getSectionName(int s);
    static double getSectionLengthBeats(int s);

private:
    std::vector<int> getScaleIntervals(ScalePreset s) const;
    int pickWeightedDegree(ScalePreset s, int sectionIdx, const std::vector<int>& intervals, std::mt19937& rng) const;
    void generateSectionPatternForTrack(int trackIdx, int sectionIdx, GenreType genre, const std::vector<int>& intervals, std::mt19937& rng);
    void initDefaultTracks();
    void flushActiveNotes(juce::MidiBuffer& midiMessages, int sampleOffset);

    double currentSampleRate = 44100.0;
    double fallbackBeatClock = 0.0;
    bool wasPlayingLastBlock = false;
    double lastEndBeat = 0.0;
    uint32_t seedCounter = 2026;

    std::set<std::pair<int, int>> activeNotes;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PrakashPagalAudioProcessor)
};
