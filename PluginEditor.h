#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include <array>
#include <memory>

class PrakashPagalAudioProcessorEditor : public juce::AudioProcessorEditor,
                                         public juce::Timer
{
public:
    explicit PrakashPagalAudioProcessorEditor(PrakashPagalAudioProcessor&);
    ~PrakashPagalAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    PrakashPagalAudioProcessor& processorRef;

    juce::TextButton newSongButton { "NEW SONG" };
    juce::ComboBox scaleCombo;
    juce::ComboBox taalCombo;
    juce::ToggleButton scaleSyncToggle { "Scale Sync" };
    juce::ToggleButton bpmSyncToggle { "BPM Sync" };
    juce::Slider humanizeSlider;
    juce::ComboBox presetsCombo;
    juce::TextButton settingsButton { "Settings" };
    juce::ComboBox resizeCombo;

    struct TrackRowUI
    {
        juce::TextButton onOffBtn;
        juce::TextButton soloBtn { "S" };
        juce::TextButton muteBtn { "M" };
        juce::ToggleButton selectBox { "" };
        juce::ComboBox chCombo;
        juce::TextButton copyTrackBtn { "Copy" };
    };
    std::array<TrackRowUI, PrakashPagalAudioProcessor::kNumTracks> trackUIs;

    std::array<juce::TextButton, PrakashPagalAudioProcessor::kNumSections> sectionButtons;
    juce::TextButton copySectionBtn { "Copy Section" };
    juce::TextButton copyAllBtn { "Copy All" };
    juce::TextButton exportMidBtn { "Export .MID" };

    std::shared_ptr<juce::FileChooser> activeFileChooser;
    float glowPhase = 0.0f;

    void showGenreMenu();
    void showSettingsDialog();
    void promptExportMidi();
    void applyUiScale(float scale);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PrakashPagalAudioProcessorEditor)
};
