#include "PluginEditor.h"
#include <cmath>

PrakashPagalAudioProcessorEditor::PrakashPagalAudioProcessorEditor(PrakashPagalAudioProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    addAndMakeVisible(newSongButton);
    newSongButton.onClick = [this] { showGenreMenu(); };

    scaleCombo.addItemList({
        "Raga Bhairav", "Raga Yaman", "Raga Bhoopali", "Raga Todi", "Raga Darbari",
        "Sambalpuri Dalkhai", "Sambalpuri Rasarkeli", "Major", "Natural Minor"
    }, 1);
    scaleCombo.setSelectedId(processorRef.currentScale + 1, juce::dontSendNotification);
    scaleCombo.onChange = [this]
    {
        processorRef.currentScale = scaleCombo.getSelectedId() - 1;
        processorRef.generateNewSong(static_cast<PrakashPagalAudioProcessor::GenreType>(processorRef.currentGenre));
        repaint();
    };
    addAndMakeVisible(scaleCombo);

    taalCombo.addItemList({
        "Keherwa (8-Beat)", "Dadra (6-Beat)", "Jhaptal (10-Beat)", "Sambalpuri Laya"
    }, 1);
    taalCombo.setSelectedId(processorRef.currentTaal + 1, juce::dontSendNotification);
    taalCombo.onChange = [this]
    {
        processorRef.currentTaal = taalCombo.getSelectedId() - 1;
        processorRef.generateNewSong(static_cast<PrakashPagalAudioProcessor::GenreType>(processorRef.currentGenre));
        repaint();
    };
    addAndMakeVisible(taalCombo);

    scaleSyncToggle.setToggleState(processorRef.scaleSyncEnabled, juce::dontSendNotification);
    scaleSyncToggle.onClick = [this] { processorRef.scaleSyncEnabled = scaleSyncToggle.getToggleState(); };
    addAndMakeVisible(scaleSyncToggle);

    bpmSyncToggle.setToggleState(processorRef.bpmSyncEnabled, juce::dontSendNotification);
    bpmSyncToggle.onClick = [this] { processorRef.bpmSyncEnabled = bpmSyncToggle.getToggleState(); };
    addAndMakeVisible(bpmSyncToggle);

    humanizeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    humanizeSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    humanizeSlider.setRange(0.0, 1.0, 0.01);
    humanizeSlider.setValue(processorRef.humanizeAmount, juce::dontSendNotification);
    humanizeSlider.onValueChange = [this]
    {
        processorRef.humanizeAmount = static_cast<float>(humanizeSlider.getValue());
    };
    addAndMakeVisible(humanizeSlider);

    presetsCombo.setTextWhenNothingSelected("Presets");
    presetsCombo.addItemList({
        "Indian Classical - Yaman Alap/Gat",
        "Sambalpuri Vintage - Old Folk Dhol",
        "Sambalpuri Modern - Electronic Groove",
        "Pop - Modern Hook",
        "Hip-Hop - Deep Beat"
    }, 1);
    presetsCombo.onChange = [this]
    {
        processorRef.applyPresetByName(presetsCombo.getText().toStdString());
        scaleCombo.setSelectedId(processorRef.currentScale + 1, juce::dontSendNotification);
        taalCombo.setSelectedId(processorRef.currentTaal + 1, juce::dontSendNotification);
        repaint();
    };
    addAndMakeVisible(presetsCombo);

    addAndMakeVisible(settingsButton);
    settingsButton.onClick = [this] { showSettingsDialog(); };

    resizeCombo.addItemList({ "75%", "100%", "125%", "150%" }, 1);
    resizeCombo.setSelectedId(2, juce::dontSendNotification);
    resizeCombo.onChange = [this]
    {
        const float scales[] = { 0.75f, 1.0f, 1.25f, 1.5f };
        int idx = juce::jlimit(0, 3, resizeCombo.getSelectedId() - 1);
        applyUiScale(scales[idx]);
    };
    addAndMakeVisible(resizeCombo);

    for (int i = 0; i < PrakashPagalAudioProcessor::kNumTracks; ++i)
    {
        auto& ui = trackUIs[i];
        ui.onOffBtn.setButtonText(processorRef.tracks[i].enabled ? "ON" : "OFF");
        ui.onOffBtn.onClick = [this, i]
        {
            processorRef.tracks[i].enabled = !processorRef.tracks[i].enabled;
            trackUIs[i].onOffBtn.setButtonText(processorRef.tracks[i].enabled ? "ON" : "OFF");
            repaint();
        };
        addAndMakeVisible(ui.onOffBtn);

        ui.soloBtn.onClick = [this, i]
        {
            processorRef.tracks[i].solo = !processorRef.tracks[i].solo;
            repaint();
        };
        addAndMakeVisible(ui.soloBtn);

        ui.muteBtn.onClick = [this, i]
        {
            processorRef.tracks[i].mute = !processorRef.tracks[i].mute;
            repaint();
        };
        addAndMakeVisible(ui.muteBtn);

        ui.selectBox.setToggleState(processorRef.tracks[i].selected, juce::dontSendNotification);
        ui.selectBox.onClick = [this, i]
        {
            processorRef.tracks[i].selected = trackUIs[i].selectBox.getToggleState();
        };
        addAndMakeVisible(ui.selectBox);

        for (int ch = 1; ch <= 16; ++ch)
            ui.chCombo.addItem("FL Ch " + juce::String(ch), ch);
        ui.chCombo.setSelectedId(processorRef.tracks[i].midiChannel, juce::dontSendNotification);
        ui.chCombo.onChange = [this, i]
        {
            processorRef.tracks[i].midiChannel = trackUIs[i].chCombo.getSelectedId();
        };
        addAndMakeVisible(ui.chCombo);

        ui.copyTrackBtn.onClick = [this, i]
        {
            processorRef.copyTrackSectionToClipboard(i, processorRef.activeSection, false);
        };
        addAndMakeVisible(ui.copyTrackBtn);
    }

    for (int s = 0; s < PrakashPagalAudioProcessor::kNumSections; ++s)
    {
        sectionButtons[s].setButtonText(PrakashPagalAudioProcessor::getSectionName(s));
        sectionButtons[s].onClick = [this, s]
        {
            processorRef.activeSection = s;
            repaint();
        };
        addAndMakeVisible(sectionButtons[s]);
    }

    copySectionBtn.onClick = [this]
    {
        processorRef.copySelectedTracksToClipboard(processorRef.activeSection, false);
    };
    addAndMakeVisible(copySectionBtn);

    copyAllBtn.onClick = [this]
    {
        processorRef.copySelectedTracksToClipboard(processorRef.activeSection, true);
    };
    addAndMakeVisible(copyAllBtn);

    exportMidBtn.onClick = [this] { promptExportMidi(); };
    addAndMakeVisible(exportMidBtn);

    applyUiScale(processorRef.uiScaleFactor);
    startTimerHz(24);
}

PrakashPagalAudioProcessorEditor::~PrakashPagalAudioProcessorEditor()
{
    stopTimer();
}

void PrakashPagalAudioProcessorEditor::timerCallback()
{
    glowPhase += 0.06f;
    repaint();
}

void PrakashPagalAudioProcessorEditor::applyUiScale(float scale)
{
    processorRef.uiScaleFactor = scale;
    int w = static_cast<int>(1160 * scale);
    int h = static_cast<int>(760 * scale);
    setSize(w, h);
}

void PrakashPagalAudioProcessorEditor::showGenreMenu()
{
    juce::PopupMenu menu;
    menu.addItem(1, "Indian Classical");
    menu.addItem(2, "Sambalpuri Vintage");
    menu.addItem(3, "Sambalpuri Modern");
    menu.addItem(4, "Pop");
    menu.addItem(5, "Hip-Hop");

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&newSongButton),
        [this](int chosenId)
        {
            if (chosenId >= 1 && chosenId <= 5)
            {
                auto g = static_cast<PrakashPagalAudioProcessor::GenreType>(chosenId - 1);
                processorRef.generateNewSong(g);
                scaleCombo.setSelectedId(processorRef.currentScale + 1, juce::dontSendNotification);
                taalCombo.setSelectedId(processorRef.currentTaal + 1, juce::dontSendNotification);
                repaint();
            }
        });
}

void PrakashPagalAudioProcessorEditor::showSettingsDialog()
{
    juce::AlertWindow::showMessageBoxAsync(
        juce::MessageBoxIconType::InfoIcon,
        "Pr@k@sh-P@g@l v3 Studio Settings",
        "BPM: " + juce::String(processorRef.currentBpm, 1) +
        "\nScale: " + juce::String(PrakashPagalAudioProcessor::getScaleName(static_cast<PrakashPagalAudioProcessor::ScalePreset>(processorRef.currentScale))) +
        "\nTaal: " + juce::String(PrakashPagalAudioProcessor::getTaalName(static_cast<PrakashPagalAudioProcessor::TaalType>(processorRef.currentTaal))) +
        "\nScale Sync: " + juce::String(processorRef.scaleSyncEnabled ? "ON" : "OFF") +
        "\nBPM Sync: " + juce::String(processorRef.bpmSyncEnabled ? "ON" : "OFF") +
        "\nStuck-Note Guard: Active (Transport Jump/Stop/Mute Note-Off)"
    );
}

void PrakashPagalAudioProcessorEditor::promptExportMidi()
{
    activeFileChooser = std::make_shared<juce::FileChooser>(
        "Export Standard MIDI File (.mid)",
        juce::File::getSpecialLocation(juce::File::userDesktopDirectory).getChildFile("PrakashPagal_v3.mid"),
        "*.mid");

    auto chooserCopy = activeFileChooser;
    chooserCopy->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [this, chooserCopy](const juce::FileChooser& fc)
        {
            auto result = fc.getResult();
            if (result != juce::File())
            {
                bool ok = processorRef.exportMidiFile(result.withFileExtension("mid"), processorRef.activeSection, false, true);
                juce::AlertWindow::showMessageBoxAsync(
                    ok ? juce::MessageBoxIconType::InfoIcon : juce::MessageBoxIconType::WarningIcon,
                    "MIDI Export",
                    ok ? "Standard MIDI (.mid) file saved successfully." : "Could not save MIDI file."
                );
            }
            activeFileChooser.reset();
        });
}

void PrakashPagalAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.fillAll(juce::Colour(0xff14161a));

    const float s = processorRef.uiScaleFactor;
    const float headerH = 64.0f * s;
    const float bottomBarH = 54.0f * s;

    g.setColour(juce::Colour(0xff1c2026));
    g.fillRect(0.0f, 0.0f, bounds.getWidth(), headerH);

    float pulse = 0.55f + 0.45f * std::sin(glowPhase);
    g.setColour(juce::Colour(0xff00e5ff).withAlpha(pulse));
    g.setFont(juce::FontOptions(20.0f * s, juce::Font::bold));
    g.drawText("Pr@k@sh-P@g@l", juce::Rectangle<float>(12.0f * s, 5.0f * s, 185.0f * s, 26.0f * s), juce::Justification::centredLeft);

    g.setColour(juce::Colours::lightgrey);
    g.setFont(juce::FontOptions(10.5f * s));
    g.drawText("BPM: " + juce::String(processorRef.currentBpm, 1) + " | " +
               juce::String(PrakashPagalAudioProcessor::getTaalName(static_cast<PrakashPagalAudioProcessor::TaalType>(processorRef.currentTaal))),
               juce::Rectangle<float>(12.0f * s, 32.0f * s, 195.0f * s, 18.0f * s), juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xff9ca3af));
    g.setFont(juce::FontOptions(9.5f * s));
    g.drawText("Scale / Raga", juce::Rectangle<float>(325.0f * s, 44.0f * s, 155.0f * s, 14.0f * s), juce::Justification::centred);
    g.drawText("Taal / Meter",  juce::Rectangle<float>(488.0f * s, 44.0f * s, 145.0f * s, 14.0f * s), juce::Justification::centred);
    g.drawText("Groove Feel",   juce::Rectangle<float>(825.0f * s, 44.0f * s, 95.0f * s,  14.0f * s), juce::Justification::centred);
    g.drawText("UI Scale",      juce::Rectangle<float>(1055.0f * s, 44.0f * s, 90.0f * s, 14.0f * s), juce::Justification::centred);

    float tracksTop = headerH + 6.0f * s;
    float tracksHeight = bounds.getHeight() - headerH - bottomBarH - 12.0f * s;
    float laneH = tracksHeight / static_cast<float>(PrakashPagalAudioProcessor::kNumTracks);

    const double secLen = PrakashPagalAudioProcessor::getSectionLengthBeats(processorRef.activeSection);

    for (int i = 0; i < PrakashPagalAudioProcessor::kNumTracks; ++i)
    {
        float y = tracksTop + i * laneH;
        auto rowRect = juce::Rectangle<float>(10.0f * s, y + 2.0f * s, bounds.getWidth() - 20.0f * s, laneH - 4.0f * s);

        g.setColour(i % 2 == 0 ? juce::Colour(0xff1e2229) : juce::Colour(0xff232830));
        g.fillRoundedRectangle(rowRect, 5.0f * s);

        bool isOn = processorRef.tracks[i].enabled;
        trackUIs[i].onOffBtn.setColour(juce::TextButton::buttonColourId, isOn ? juce::Colour(0xff1b8a3e) : juce::Colour(0xffa62626));
        trackUIs[i].onOffBtn.setColour(juce::TextButton::textColourOffId, juce::Colours::white);

        trackUIs[i].soloBtn.setColour(juce::TextButton::buttonColourId,
            processorRef.tracks[i].solo ? juce::Colour(0xffeab308) : juce::Colour(0xff374151));
        trackUIs[i].muteBtn.setColour(juce::TextButton::buttonColourId,
            processorRef.tracks[i].mute ? juce::Colour(0xffdc2626) : juce::Colour(0xff374151));

        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(12.0f * s, juce::Font::bold));
        g.drawText(processorRef.tracks[i].name + "  [" + processorRef.tracks[i].generatedTag + "]",
                   juce::Rectangle<float>(205.0f * s, y + 3.0f * s, 340.0f * s, 17.0f * s), juce::Justification::centredLeft);

        g.setColour(juce::Colour(0xff9fb0c7));
        g.setFont(juce::FontOptions(10.0f * s));
        g.drawText("Inst: " + processorRef.tracks[i].suggestedInstruments,
                   juce::Rectangle<float>(205.0f * s, y + 20.0f * s, 340.0f * s, 15.0f * s), juce::Justification::centredLeft);

        auto midiBox = juce::Rectangle<float>(765.0f * s, y + 5.0f * s, bounds.getWidth() - 783.0f * s, laneH - 10.0f * s);
        g.setColour(juce::Colour(0xff12151a));
        g.fillRoundedRectangle(midiBox, 3.0f * s);

        g.setColour(isOn ? juce::Colour(0xff38bdf8) : juce::Colour(0xffef4444).withAlpha(0.45f));
        const auto& secNotes = processorRef.tracks[i].sectionNotes[processorRef.activeSection];
        for (const auto& n : secNotes)
        {
            float nx = midiBox.getX() + static_cast<float>(n.startBeat / secLen) * midiBox.getWidth();
            float nw = std::max(4.0f * s, static_cast<float>(n.lengthBeats / secLen) * midiBox.getWidth());
            float ny = midiBox.getY() + 3.0f * s + (1.0f - ((n.noteNumber % 24) / 24.0f)) * (midiBox.getHeight() - 10.0f * s);
            g.fillRect(nx, ny, nw, 3.5f * s);
        }
    }

    auto greyBar = juce::Rectangle<float>(0.0f, bounds.getHeight() - bottomBarH, bounds.getWidth(), bottomBarH);
    g.setColour(juce::Colour(0xff5a5f66));
    g.fillRect(greyBar);

    for (int sIdx = 0; sIdx < PrakashPagalAudioProcessor::kNumSections; ++sIdx)
    {
        bool active = (processorRef.activeSection == sIdx);
        sectionButtons[sIdx].setColour(juce::TextButton::buttonColourId,
                                      active ? juce::Colour(0xff0284c7) : juce::Colour(0xff3b3f45));
    }
}

void PrakashPagalAudioProcessorEditor::resized()
{
    const float s = processorRef.uiScaleFactor;
    int w = getWidth();
    int h = getHeight();
    int headerH = static_cast<int>(64 * s);
    int bottomBarH = static_cast<int>(54 * s);

    newSongButton.setBounds(static_cast<int>(200 * s), static_cast<int>(10 * s), static_cast<int>(115 * s), static_cast<int>(32 * s));
    scaleCombo.setBounds(static_cast<int>(325 * s), static_cast<int>(12 * s), static_cast<int>(155 * s), static_cast<int>(28 * s));
    taalCombo.setBounds(static_cast<int>(488 * s), static_cast<int>(12 * s), static_cast<int>(145 * s), static_cast<int>(28 * s));
    scaleSyncToggle.setBounds(static_cast<int>(640 * s), static_cast<int>(12 * s), static_cast<int>(92 * s), static_cast<int>(28 * s));
    bpmSyncToggle.setBounds(static_cast<int>(735 * s), static_cast<int>(12 * s), static_cast<int>(86 * s), static_cast<int>(28 * s));
    humanizeSlider.setBounds(static_cast<int>(825 * s), static_cast<int>(14 * s), static_cast<int>(95 * s), static_cast<int>(24 * s));
    presetsCombo.setBounds(static_cast<int>(926 * s), static_cast<int>(12 * s), static_cast<int>(122 * s), static_cast<int>(28 * s));
    resizeCombo.setBounds(static_cast<int>(1055 * s), static_cast<int>(12 * s), static_cast<int>(90 * s), static_cast<int>(28 * s));
    settingsButton.setBounds(static_cast<int>(926 * s), static_cast<int>(42 * s), static_cast<int>(122 * s), static_cast<int>(18 * s));

    float tracksTop = headerH + 6.0f * s;
    float tracksHeight = h - headerH - bottomBarH - 12.0f * s;
    float laneH = tracksHeight / static_cast<float>(PrakashPagalAudioProcessor::kNumTracks);

    for (int i = 0; i < PrakashPagalAudioProcessor::kNumTracks; ++i)
    {
        int y = static_cast<int>(tracksTop + i * laneH + 5.0f * s);
        int bh = static_cast<int>(laneH - 10.0f * s);

        trackUIs[i].selectBox.setBounds(static_cast<int>(18 * s), y, static_cast<int>(24 * s), bh);
        trackUIs[i].onOffBtn.setBounds(static_cast<int>(46 * s), y, static_cast<int>(54 * s), bh);
        trackUIs[i].soloBtn.setBounds(static_cast<int>(104 * s), y, static_cast<int>(28 * s), bh);
        trackUIs[i].muteBtn.setBounds(static_cast<int>(136 * s), y, static_cast<int>(28 * s), bh);

        trackUIs[i].chCombo.setBounds(static_cast<int>(550 * s), y, static_cast<int>(115 * s), bh);
        trackUIs[i].copyTrackBtn.setBounds(static_cast<int>(672 * s), y, static_cast<int>(84 * s), bh);
    }

    int by = h - bottomBarH + static_cast<int>(10 * s);
    int bHeight = static_cast<int>(34 * s);
    for (int sIdx = 0; sIdx < PrakashPagalAudioProcessor::kNumSections; ++sIdx)
    {
        sectionButtons[sIdx].setBounds(static_cast<int>((16 + sIdx * 108) * s), by, static_cast<int>(100 * s), bHeight);
    }
    exportMidBtn.setBounds(w - static_cast<int>(355 * s), by, static_cast<int>(108 * s), bHeight);
    copySectionBtn.setBounds(w - static_cast<int>(240 * s), by, static_cast<int>(110 * s), bHeight);
    copyAllBtn.setBounds(w - static_cast<int>(120 * s), by, static_cast<int>(104 * s), bHeight);
}
