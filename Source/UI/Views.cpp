#include "Views.h"
#include "Plugin/ParameterIDs.h"

namespace acna
{
namespace
{
juce::Rectangle<int> contentOf (const Panel& panel)
{
    return panel.getBounds().reduced (14).withTrimmedTop (30);
}
} // namespace

// ---------------------------------------------------------------------------
// Routing graph display
// ---------------------------------------------------------------------------
RoutingGraphDisplay::RoutingGraphDisplay (ACNAAudioProcessor& processor)
    : proc (processor)
{
    setInterceptsMouseClicks (false, false);
    startTimerHz (8);
}

void RoutingGraphDisplay::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (6.0f);

    g.setColour (ParacosmLookAndFeel::panelDeep);
    g.fillRoundedRectangle (bounds, 3.0f);

    // grid
    g.setColour (ParacosmLookAndFeel::line.withAlpha (0.3f));
    for (int i = 1; i < 6; ++i)
    {
        const float x = bounds.getX() + bounds.getWidth() * (float) i / 6.0f;
        g.drawVerticalLine ((int) x, bounds.getY(), bounds.getBottom());
    }
    for (int i = 1; i < 4; ++i)
    {
        const float y = bounds.getY() + bounds.getHeight() * (float) i / 4.0f;
        g.drawHorizontalLine ((int) y, bounds.getX(), bounds.getRight());
    }

    struct NodeLayout
    {
        NodeId id;
        float x, y;
    };

    const NodeLayout nodes[] = {
        { NodeId::Abyss, 0.12f, 0.20f },
        { NodeId::Fracture, 0.12f, 0.52f },
        { NodeId::Subcore, 0.12f, 0.82f },
        { NodeId::Mutant, 0.38f, 0.18f },
        { NodeId::Parasite, 0.38f, 0.50f },
        { NodeId::Void, 0.38f, 0.82f },
        { NodeId::Output, 0.86f, 0.50f },
    };

    auto nodeCentre = [&] (NodeId id) {
        for (const auto& n : nodes)
            if (n.id == id)
                return juce::Point<float> (bounds.getX() + bounds.getWidth() * n.x,
                                           bounds.getY() + bounds.getHeight() * n.y);
        return bounds.getCentre();
    };

    const auto connections = proc.getRoutingConnections();

    for (const auto& c : connections)
    {
        const auto a = nodeCentre (c.from);
        const auto b = nodeCentre (c.to);

        juce::Colour colour = ParacosmLookAndFeel::accentDim;
        if (c.kind == ConnectionKind::Fm)
            colour = ParacosmLookAndFeel::violet;
        else if (c.kind == ConnectionKind::Feedback)
            colour = ParacosmLookAndFeel::warning;
        else if (c.kind == ConnectionKind::Control)
            colour = ParacosmLookAndFeel::textDim;
        else if (c.kind == ConnectionKind::Spectral)
            colour = ParacosmLookAndFeel::violet.withAlpha (0.85f);

        juce::Path path;
        path.startNewSubPath (a);
        const float midX = (a.x + b.x) * 0.5f;
        path.cubicTo (midX, a.y, midX, b.y, b.x, b.y);
        g.setColour (colour.withAlpha (0.75f));
        g.strokePath (path, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved));
    }

    for (const auto& n : nodes)
    {
        const auto centre = nodeCentre (n.id);
        const auto box = juce::Rectangle<float> (94.0f, 30.0f).withCentre (centre);

        g.setColour (ParacosmLookAndFeel::panel);
        g.fillRoundedRectangle (box, 3.0f);
        g.setColour (n.id == NodeId::Subcore ? ParacosmLookAndFeel::accent : ParacosmLookAndFeel::line);
        g.drawRoundedRectangle (box, 3.0f, n.id == NodeId::Subcore ? 1.6f : 1.0f);

        g.setColour (n.id == NodeId::Subcore ? ParacosmLookAndFeel::accent : ParacosmLookAndFeel::text);
        g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
        g.drawText (getNodeName (n.id), box, juce::Justification::centred, false);
    }

    g.setColour (ParacosmLookAndFeel::textDim);
    g.setFont (juce::Font (juce::FontOptions (9.0f)));
    g.drawText ("EDITABLE ENGINE ROUTING / INTER-ENGINE SENDS ARE 1–4 BLOCKS DELAYED",
                bounds.reduced (8.0f).removeFromBottom (16.0f),
                juce::Justification::bottomRight, false);
}

// ---------------------------------------------------------------------------
// COSMOS
// ---------------------------------------------------------------------------
CosmosView::CosmosView (ACNAAudioProcessor& processor)
    : proc (processor),
      scope (processor),
      motionKnobs (processor.getApvts(),
                   { { param::abyssFrame, "Table" },
                     { param::abyssFold, "Fold" },
                     { param::abyssCutoff, "Cutoff" },
                     { param::abyssRes, "Reso" } },
                   4),
      performanceKnobs (processor.getApvts(),
                        { { param::ampAttack, "Attack" },
                          { param::ampDecay, "Decay" },
                          { param::ampSustain, "Sustain" },
                          { param::ampRelease, "Release" },
                          { param::glideTime, "Glide" } },
                        5),
      outputKnobs (processor.getApvts(),
                   { { param::drive, "Drive" },
                     { param::outputGain, "Output" },
                     { param::subLevel, "Sub Level" },
                     { param::stereoWidth, "Width" } },
                   4),
      voiceMode (processor.getApvts(), param::voiceMode, "Voice Mode"),
      oversamplingChoice (processor.getApvts(), param::oversampling, "Oversampling")
{
    addAndMakeVisible (motionPanel);
    addAndMakeVisible (scopePanel);
    addAndMakeVisible (performancePanel);
    addAndMakeVisible (outputPanel);

    performancePanel.setAccentColour (ParacosmLookAndFeel::amber);
    outputPanel.setAccentColour (ParacosmLookAndFeel::violet);

    addAndMakeVisible (motionKnobs);
    addAndMakeVisible (scope);
    addAndMakeVisible (performanceKnobs);
    addAndMakeVisible (outputKnobs);
    addAndMakeVisible (voiceMode);
    addAndMakeVisible (oversamplingChoice);

    addAndMakeVisible (mutateButton);
    addAndMakeVisible (dnaButton);
    mutateButton.onClick = [this] { proc.mutatePatch(); };
    dnaButton.onClick = [this] { proc.generateDna(); };

    statusLabel = makeInfoLabel ("READY", 10.0f, ParacosmLookAndFeel::accentDim);
    dnaLabel = makeInfoLabel ("DNA", 9.5f, ParacosmLookAndFeel::textDim);
    addAndMakeVisible (*statusLabel);
    addAndMakeVisible (*dnaLabel);

    startTimerHz (12);
}

void CosmosView::resized()
{
    auto area = getLocalBounds().reduced (14);
    auto top = area.removeFromTop (juce::jmax (200, area.getHeight() * 45 / 100));

    motionPanel.setBounds (top.removeFromLeft (juce::jmin (360, top.getWidth() / 3)));
    top.removeFromLeft (12);
    scopePanel.setBounds (top);

    area.removeFromTop (12);
    outputPanel.setBounds (area.removeFromRight (juce::jmin (440, area.getWidth() / 2)));
    area.removeFromRight (12);
    performancePanel.setBounds (area);

    motionKnobs.setBounds (contentOf (motionPanel).withTrimmedTop (8));
    scope.setBounds (contentOf (scopePanel).reduced (2));

    auto perf = contentOf (performancePanel);
    voiceMode.setBounds (perf.removeFromTop (38).removeFromLeft (220));
    perf.removeFromTop (6);
    statusLabel->setBounds (perf.removeFromBottom (18));
    performanceKnobs.setBounds (perf);

    auto out = contentOf (outputPanel);
    dnaLabel->setBounds (out.removeFromBottom (18));
    auto buttonRow = out.removeFromBottom (28);
    mutateButton.setBounds (buttonRow.removeFromLeft (buttonRow.getWidth() / 2 - 4));
    buttonRow.removeFromLeft (8);
    dnaButton.setBounds (buttonRow);
    out.removeFromBottom (6);
    oversamplingChoice.setBounds (out.removeFromBottom (34).removeFromRight (190));
    out.removeFromBottom (4);
    outputKnobs.setBounds (out);
}

void CosmosView::timerCallback()
{
    statusLabel->setText (proc.getStatusText(), juce::dontSendNotification);
    dnaLabel->setText ("DNA " + proc.getDnaCode() + "  ·  " + proc.getPatchName(),
                       juce::dontSendNotification);
}

// ---------------------------------------------------------------------------
// ENGINES
// ---------------------------------------------------------------------------
EnginePage::EnginePage (juce::String title, juce::String subtitle,
                        juce::AudioProcessorValueTreeState& apvts,
                        std::vector<ParamSpec> knobs,
                        int columns,
                        juce::Colour accent,
                        std::vector<ParamSpec> choices)
    : panel (std::move (title), std::move (subtitle)),
      grid (apvts, std::move (knobs), columns, 190)
{
    panel.setAccentColour (accent);
    addAndMakeVisible (panel);
    addAndMakeVisible (grid);

    for (const auto& spec : choices)
    {
        auto* choice = new ParamChoice (apvts, spec.id, spec.label);
        addAndMakeVisible (choice);
        choiceBoxes.add (choice);
    }
}

void EnginePage::resized()
{
    panel.setBounds (getLocalBounds());
    auto content = panel.getBounds().reduced (16).withTrimmedTop (34);

    if (! choiceBoxes.isEmpty())
    {
        const int choiceHeight = 38;
        auto choiceRow = content.removeFromBottom (choiceHeight);
        const int width = choiceRow.getWidth() / choiceBoxes.size();
        for (auto* choice : choiceBoxes)
            choice->setBounds (choiceRow.removeFromLeft (width).reduced (4, 0));
        content.removeFromBottom (6);
    }

    grid.setBounds (content);
}

EnginesView::EnginesView (ACNAAudioProcessor& processor)
    : proc (processor)
{
    auto& apvts = processor.getApvts();

    pages.add (new EnginePage ("ABYSS", "WAVETABLE / SPECTRAL", apvts,
                               { { param::abyssFrame, "Table" },
                                 { param::abyssFold, "Fold" },
                                 { param::abyssDetune, "Detune" },
                                 { param::abyssCutoff, "Cutoff" },
                                 { param::abyssRes, "Reso" },
                                 { param::abyssPitch, "Pitch" },
                                 { param::abyssLevel, "Level" } },
                               7,
                               ParacosmLookAndFeel::cyan,
                               { { param::abyssSource, "Table Source" } }));

    pages.add (new EnginePage ("FRACTURE", "FM / PHASE / WAVEFOLD", apvts,
                               { { param::fractureRatio, "Ratio" },
                                 { param::fractureIndex, "Index" },
                                 { param::fractureFeedback, "Feedback" },
                                 { param::fractureFold, "Fold" },
                                 { param::fractureCutoff, "Cutoff" },
                                 { param::fractureRes, "Reso" },
                                 { param::fracturePitch, "Pitch" },
                                 { param::fractureLevel, "Level" } },
                               4,
                               ParacosmLookAndFeel::violet));

    pages.add (new EnginePage ("MUTANT", "ANALOGUE / OSC INTERACTION", apvts,
                               { { param::mutantLevel, "Level" },
                                 { param::mutantDetune, "Detune" },
                                 { param::mutantCutoff, "Cutoff" },
                                 { param::mutantRes, "Reso" },
                                 { param::mutantSync, "Sync" },
                                 { param::mutantRing, "Ring" },
                                 { param::mutantDrive, "Drive" },
                                 { param::mutantPitch, "Pitch" } },
                               4,
                               ParacosmLookAndFeel::magenta,
                               { { param::mutantWave, "Wave" },
                                 { param::mutantStack, "Stack" } }));

    pages.add (new EnginePage ("PARASITE", "FEEDBACK / RESONATOR", apvts,
                               { { param::parasiteLevel, "Level" },
                                 { param::parasiteFeedback, "Feedback" },
                                 { param::parasiteRatio, "Ratio" },
                                 { param::parasiteCutoff, "Cutoff" },
                                 { param::parasiteSelfMod, "Self Mod" },
                                 { param::parasitePitch, "Pitch" } },
                               3,
                               ParacosmLookAndFeel::lime));

    pages.add (new EnginePage ("VOID", "DIGITAL / PROCEDURAL", apvts,
                               { { param::voidLevel, "Level" },
                                 { param::voidBits, "Bits" },
                                 { param::voidDownsample, "Downsample" },
                                 { param::voidNoise, "Noise" },
                                 { param::voidCutoff, "Cutoff" },
                                 { param::voidPitch, "Pitch" } },
                               3,
                               ParacosmLookAndFeel::amber,
                               { { param::voidAlgorithm, "Algorithm" } }));

    static const char* names[] = { "ABYSS", "FRACTURE", "MUTANT", "PARASITE", "VOID" };

    tabs.setTabBarDepth (27);
    tabs.setComponentID ("engineTabs");
    tabs.setOutline (0);
    tabs.setColour (juce::TabbedComponent::backgroundColourId, juce::Colours::transparentBlack);
    for (int i = 0; i < pages.size(); ++i)
        tabs.addTab (names[i], ParacosmLookAndFeel::background, pages[i], false);

    tabs.setCurrentTabIndex (0);
    addAndMakeVisible (tabs);
}

void EnginesView::resized()
{
    tabs.setBounds (getLocalBounds().reduced (10));
}

// ---------------------------------------------------------------------------
// MATRIX
// ---------------------------------------------------------------------------
RoutingEditor::RoutingEditor (ACNAAudioProcessor& processor)
    : proc (processor)
{
    static const NodeId sources[] = { NodeId::Abyss, NodeId::Fracture, NodeId::Mutant,
                                      NodeId::Parasite, NodeId::Void, NodeId::Subcore };
    static const NodeId destinations[] = { NodeId::Abyss, NodeId::Fracture, NodeId::Mutant,
                                           NodeId::Parasite, NodeId::Void, NodeId::Output };

    for (auto node : sources)
        sourceBox.addItem (getNodeName (node), (int) node + 1);
    for (auto node : destinations)
        destinationBox.addItem (getNodeName (node), (int) node + 1);

    sourceBox.setSelectedId ((int) NodeId::Abyss + 1, juce::dontSendNotification);
    destinationBox.setSelectedId ((int) NodeId::Output + 1, juce::dontSendNotification);

    kindBox.addItem ("Audio", 1);
    kindBox.addItem ("FM / Phase", 2);
    kindBox.addItem ("Control (envelope)", 3);
    kindBox.addItem ("Spectral (tilt)", 4);
    kindBox.addItem ("Feedback (delayed)", 5);
    kindBox.setSelectedId (1, juce::dontSendNotification);
    kindBox.onChange = [this] {
        if (kindBox.getSelectedId() == 5 && gainSlider.getValue() > 0.95)
            gainSlider.setValue (0.85, juce::dontSendNotification);
    };

    gainSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    gainSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 54, 16);
    gainSlider.setRange (0.0, 1.0, 0.01);
    gainSlider.setValue (1.0, juce::dontSendNotification);

    delaySlider.setSliderStyle (juce::Slider::LinearHorizontal);
    delaySlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 36, 16);
    delaySlider.setRange (1.0, 4.0, 1.0);
    delaySlider.setValue (1.0, juce::dontSendNotification);

    delayLabel.setText ("DELAY / BLOCKS", juce::dontSendNotification);
    delayLabel.setFont (juce::Font (juce::FontOptions (8.5f, juce::Font::bold)));
    delayLabel.setColour (juce::Label::textColourId, ParacosmLookAndFeel::textDim);
    delayLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (delayLabel);
    addAndMakeVisible (delaySlider);

    addButton.onClick = [this] { addRoute(); };
    removeButton.onClick = [this] { removeRoute(); };
    resetButton.onClick = [this] {
        proc.resetRoutes();
        statusLabel.setText ("ROUTING RESET TO DEFAULT", juce::dontSendNotification);
        refreshConnections();
    };

    statusLabel.setText ("ADD A VALID ROUTE", juce::dontSendNotification);
    statusLabel.setFont (juce::Font (juce::FontOptions (9.5f)));
    statusLabel.setColour (juce::Label::textColourId, ParacosmLookAndFeel::textDim);
    statusLabel.setJustificationType (juce::Justification::centredLeft);

    juce::Component* children[] = {
        &sourceBox, &destinationBox, &kindBox, &gainSlider, &connectionsBox,
        &addButton, &removeButton, &resetButton, &statusLabel, &delayLabel, &delaySlider
    };
    for (auto* c : children)
        addAndMakeVisible (c);

    startTimerHz (5);
    refreshConnections();
}

void RoutingEditor::resized()
{
    auto area = getLocalBounds();
    auto row1 = area.removeFromTop (34);
    sourceBox.setBounds (row1.removeFromLeft (row1.getWidth() / 2 - 4));
    row1.removeFromLeft (8);
    destinationBox.setBounds (row1);

    area.removeFromTop (4);
    auto row2 = area.removeFromTop (34);
    kindBox.setBounds (row2.removeFromLeft (row2.getWidth() / 2 - 4));
    row2.removeFromLeft (8);
    gainSlider.setBounds (row2);

    area.removeFromTop (4);
    auto row3 = area.removeFromTop (30);
    delayLabel.setBounds (row3.removeFromLeft (90));
    delaySlider.setBounds (row3);

    area.removeFromTop (4);
    auto row4 = area.removeFromTop (34);
    connectionsBox.setBounds (row4.removeFromLeft (row4.getWidth() * 2 / 3 - 4));
    row4.removeFromLeft (8);
    removeButton.setBounds (row4);

    area.removeFromTop (6);
    auto row5 = area.removeFromTop (28);
    addButton.setBounds (row5.removeFromLeft (row5.getWidth() / 2 - 4));
    row5.removeFromLeft (8);
    resetButton.setBounds (row5);

    statusLabel.setBounds (area.removeFromTop (22));
}

void RoutingEditor::addRoute()
{
    const int from = sourceBox.getSelectedId() - 1;
    const int to = destinationBox.getSelectedId() - 1;
    if (from < 0 || to < 0 || from == to)
    {
        statusLabel.setText ("REJECTED: CHOOSE DIFFERENT NODES", juce::dontSendNotification);
        return;
    }

    Connection connection;
    connection.from = (NodeId) from;
    connection.to = (NodeId) to;
    connection.kind = kindBox.getSelectedId() == 5 ? ConnectionKind::Feedback
                  : kindBox.getSelectedId() == 4 ? ConnectionKind::Spectral
                  : kindBox.getSelectedId() == 3 ? ConnectionKind::Control
                  : kindBox.getSelectedId() == 2 ? ConnectionKind::Fm
                                                 : ConnectionKind::Audio;
    connection.gain = (float) gainSlider.getValue();
    connection.delaySamples = (int) delaySlider.getValue();
    if (connection.kind == ConnectionKind::Feedback)
        connection.delaySamples = juce::jmax (1, connection.delaySamples);

    juce::String error;
    if (! proc.addRoute (connection, error))
    {
        statusLabel.setText ("REJECTED: " + error, juce::dontSendNotification);
        return;
    }

    statusLabel.setText ("ROUTE ADDED", juce::dontSendNotification);
    refreshConnections();
}

void RoutingEditor::removeRoute()
{
    const int index = connectionsBox.getSelectedItemIndex();
    const auto connections = proc.getRoutingConnections();
    if (index < 0 || index >= (int) connections.size())
    {
        statusLabel.setText ("SELECT A ROUTE TO REMOVE", juce::dontSendNotification);
        return;
    }

    const auto& c = connections[(size_t) index];
    if (proc.removeRoute ((int) c.from, (int) c.to, (int) c.kind))
        statusLabel.setText ("ROUTE REMOVED", juce::dontSendNotification);
    else
        statusLabel.setText ("COULD NOT REMOVE ROUTE", juce::dontSendNotification);

    refreshConnections();
}

void RoutingEditor::refreshConnections()
{
    const auto connections = proc.getRoutingConnections();

    juce::String signature;
    for (const auto& c : connections)
        signature << (int) c.from << ":" << (int) c.to << ":" << (int) c.kind << ":" << c.gain << ";";

    if (signature == lastSignature)
        return;

    lastSignature = signature;
    const int previous = connectionsBox.getSelectedItemIndex();
    connectionsBox.clear (juce::dontSendNotification);

    for (int i = 0; i < (int) connections.size(); ++i)
    {
        const auto& c = connections[(size_t) i];
        connectionsBox.addItem (juce::String (getNodeName (c.from)) + " > "
                                    + getNodeName (c.to) + "  ["
                                    + getConnectionKindName (c.kind) + "  "
                                    + juce::String (juce::roundToInt (c.gain * 100.0f)) + "%]",
                                i + 1);
    }

    if (connectionsBox.getNumItems() > 0)
        connectionsBox.setSelectedItemIndex (juce::jlimit (0, connectionsBox.getNumItems() - 1,
                                                          previous < 0 ? 0 : previous),
                                             juce::dontSendNotification);
}

void RoutingEditor::timerCallback()
{
    refreshConnections();
}

MatrixView::MatrixView (ACNAAudioProcessor& processor)
    : proc (processor),
      graph (processor),
      routingEditor (processor),
      routeKnobs (processor.getApvts(),
                  { { param::routeAbyssToFracture, "ABYSS > FRACTURE" },
                    { param::routeFractureToAbyss, "FRACTURE > ABYSS FM" },
                    { param::routeFeedback, "ABYSS Feedback" } },
                  3)
{
    addAndMakeVisible (graphPanel);
    addAndMakeVisible (routingPanel);
    addAndMakeVisible (crossModPanel);
    addAndMakeVisible (graph);
    addAndMakeVisible (routingEditor);
    addAndMakeVisible (routeKnobs);

    routingPanel.setAccentColour (ParacosmLookAndFeel::magenta);
    crossModPanel.setAccentColour (ParacosmLookAndFeel::amber);

    graphStatus = makeInfoLabel ("VALIDATED", 10.0f, ParacosmLookAndFeel::accent);
    notes = makeInfoLabel (
        "AUDIO-RATE CYCLES ARE REJECTED.\n"
        "BETWEEN-ENGINE SENDS USE THE PREVIOUS\n"
        "BLOCK, SO CYCLES STAY BOUNDED.\n"
        "FEEDBACK EDGES REQUIRE A DELAY.\n"
        "THE THREE MACROS ABOVE REMAIN\n"
        "SAME-BLOCK FM / DELAYED FEEDBACK.",
        10.0f, ParacosmLookAndFeel::textDim);
    notes->setJustificationType (juce::Justification::topLeft);

    addAndMakeVisible (*graphStatus);
    addAndMakeVisible (*notes);

    startTimerHz (5);
}

void MatrixView::resized()
{
    auto area = getLocalBounds().reduced (14);
    graphPanel.setBounds (area.removeFromTop (juce::jmax (250, area.getHeight() * 45 / 100)));
    area.removeFromTop (12);

    routingPanel.setBounds (area.removeFromLeft (area.getWidth() * 58 / 100 - 6));
    area.removeFromLeft (12);
    crossModPanel.setBounds (area);

    auto g = contentOf (graphPanel);
    graphStatus->setBounds (g.removeFromTop (16).removeFromRight (260));
    graph.setBounds (g);

    routingEditor.setBounds (contentOf (routingPanel).reduced (4, 2));

    auto cross = contentOf (crossModPanel);
    routeKnobs.setBounds (cross.removeFromTop (150));
    notes->setBounds (cross.reduced (6, 2));
}

void MatrixView::timerCallback()
{
    graphStatus->setText (proc.getGraphStatus(), juce::dontSendNotification);
}

// ---------------------------------------------------------------------------
// REGENESIS
// ---------------------------------------------------------------------------
RegenesisView::RegenesisView (ACNAAudioProcessor& processor)
    : proc (processor),
      harvestSource (processor.getApvts(), param::harvestSource, "Capture Source"),
      dissectOrder (processor.getApvts(), param::dissectOrder, "Slice Order"),
      harvestKnobs (processor.getApvts(), { { param::harvestSeconds, "Length" } }, 1),
      dissectKnobs (processor.getApvts(),
                    { { param::dissectMix, "Mix" },
                      { param::dissectSliceMs, "Slice" },
                      { param::dissectStretch, "Stretch" } },
                    3),
      shardKnobs (processor.getApvts(),
                  { { param::shardMix, "Mix" },
                    { param::shardPosition, "Position" },
                    { param::shardSize, "Size" },
                    { param::shardDensity, "Density" },
                    { param::shardScatter, "Scatter" },
                    { param::shardPitch, "Pitch" } },
                  3),
      phantomKnobs (processor.getApvts(),
                    { { param::phantomMix, "Phantom Mix" },
                      { param::reconstructPitch, "Detect Hz" } },
                    2, 100),
      rebirthKnobs (processor.getApvts(),
                    { { param::rebirthMix, "Rebirth Mix" },
                      { param::rebirthPitch, "Pitch" } },
                    2, 96),
      reverseToggle (processor.getApvts(), param::shardReverse, "Reverse"),
      freezeToggle (processor.getApvts(), param::phantomFreeze, "Freeze"),
      rebirthReverseToggle (processor.getApvts(), param::rebirthReverse, "Reverse"),
      captureMeter (processor)
{
    addAndMakeVisible (harvestPanel);
    addAndMakeVisible (dissectPanel);
    addAndMakeVisible (shardPanel);
    addAndMakeVisible (phantomPanel);
    addAndMakeVisible (rebirthPanel);
    addAndMakeVisible (statusPanel);

    harvestPanel.setAccentColour (ParacosmLookAndFeel::lime);
    dissectPanel.setAccentColour (ParacosmLookAndFeel::lime);
    shardPanel.setAccentColour (ParacosmLookAndFeel::lime);
    phantomPanel.setAccentColour (ParacosmLookAndFeel::violet);
    rebirthPanel.setAccentColour (ParacosmLookAndFeel::magenta);
    statusPanel.setAccentColour (ParacosmLookAndFeel::cyan);

    addAndMakeVisible (harvestSource);
    addAndMakeVisible (dissectOrder);
    addAndMakeVisible (harvestKnobs);
    addAndMakeVisible (dissectKnobs);
    addAndMakeVisible (shardKnobs);
    addAndMakeVisible (phantomKnobs);
    addAndMakeVisible (rebirthKnobs);
    addAndMakeVisible (reverseToggle);
    addAndMakeVisible (freezeToggle);
    addAndMakeVisible (rebirthReverseToggle);

    addAndMakeVisible (captureButton);
    addAndMakeVisible (reconstructButton);
    addAndMakeVisible (rebirthButton);
    addAndMakeVisible (rebirthPrev);
    addAndMakeVisible (rebirthNext);
    addAndMakeVisible (captureMeter);
    captureButton.onClick = [this] { proc.captureNow(); };
    reconstructButton.onClick = [this] { proc.reconstructNow(); };
    rebirthButton.onClick = [this] { proc.rebirthNow(); };
    rebirthPrev.onClick = [this] { proc.previousRebirthGeneration(); };
    rebirthNext.onClick = [this] { proc.nextRebirthGeneration(); };

    statusLabel = makeInfoLabel ("READY", 10.0f, ParacosmLookAndFeel::accentDim);
    materialLabel = makeInfoLabel ("NO MATERIAL", 9.5f, ParacosmLookAndFeel::textDim);
    rebirthLabel = makeInfoLabel ("GEN 0 / SLOT 1 / EMPTY", 9.5f, ParacosmLookAndFeel::textDim);
    loopLabel = makeInfoLabel (
        "DISSECT SLICES / REORDERS · SHARD GRANULARISES · PHANTOM FREEZES.\n"
        "REBIRTH CAPTURES THE PROCESSED MASTER AS A LOOPABLE GENERATION.\n"
        "CAPTURED AUDIO IS NOT EMBEDDED IN PRESETS.",
        10.0f, ParacosmLookAndFeel::textDim);
    loopLabel->setJustificationType (juce::Justification::topLeft);

    addAndMakeVisible (*statusLabel);
    addAndMakeVisible (*materialLabel);
    addAndMakeVisible (*rebirthLabel);
    addAndMakeVisible (*loopLabel);

    startTimerHz (10);
}

void RegenesisView::resized()
{
    auto area = getLocalBounds().reduced (14);
    auto row1 = area.removeFromTop (area.getHeight() * 45 / 100);

    const int column = row1.getWidth() / 3;
    harvestPanel.setBounds (row1.removeFromLeft (column - 8));
    row1.removeFromLeft (12);
    dissectPanel.setBounds (row1.removeFromLeft (column - 8));
    row1.removeFromLeft (12);
    shardPanel.setBounds (row1);

    area.removeFromTop (12);
    auto row2 = area.removeFromTop (area.getHeight() * 60 / 100);
    phantomPanel.setBounds (row2.removeFromLeft (row2.getWidth() / 2 - 6));
    row2.removeFromLeft (12);
    rebirthPanel.setBounds (row2);

    area.removeFromTop (12);
    statusPanel.setBounds (area);

    auto harvest = contentOf (harvestPanel);
    harvestSource.setBounds (harvest.removeFromTop (38));
    harvest.removeFromTop (4);
    auto captureRow = harvest.removeFromBottom (28);
    captureButton.setBounds (captureRow.removeFromLeft (captureRow.getWidth() / 2 - 4));
    captureRow.removeFromLeft (8);
    materialLabel->setBounds (captureRow);
    harvestKnobs.setBounds (harvest.removeFromLeft (150));

    auto dissect = contentOf (dissectPanel);
    dissectOrder.setBounds (dissect.removeFromBottom (38));
    dissectKnobs.setBounds (dissect);

    auto shard = contentOf (shardPanel);
    reverseToggle.setBounds (shard.removeFromBottom (26));
    shardKnobs.setBounds (shard);

    auto phantom = contentOf (phantomPanel);
    freezeToggle.setBounds (phantom.removeFromTop (26));
    reconstructButton.setBounds (phantom.removeFromBottom (28).removeFromLeft (220));
    phantomKnobs.setBounds (phantom);

    auto rebirth = contentOf (rebirthPanel);
    auto rebirthRow = rebirth.removeFromBottom (28);
    rebirthPrev.setBounds (rebirthRow.removeFromLeft (26));
    rebirthRow.removeFromLeft (3);
    rebirthNext.setBounds (rebirthRow.removeFromLeft (26));
    rebirthRow.removeFromLeft (6);
    rebirthButton.setBounds (rebirthRow.removeFromLeft (190));
    rebirthRow.removeFromLeft (6);
    rebirthReverseToggle.setBounds (rebirthRow);
    rebirthLabel->setBounds (rebirth.removeFromBottom (18));
    rebirthKnobs.setBounds (rebirth);

    auto status = contentOf (statusPanel);
    auto statusRow = status.removeFromTop (26);
    statusLabel->setBounds (statusRow.removeFromLeft (statusRow.getWidth() / 2));
    captureMeter.setBounds (statusRow.removeFromRight (360));
    loopLabel->setBounds (status.reduced (2, 4));
}

void RegenesisView::timerCallback()
{
    statusLabel->setText (proc.getStatusText(), juce::dontSendNotification);
    materialLabel->setText (proc.getMaterialStatus(), juce::dontSendNotification);

    if (proc.isRebirthCapturing())
        rebirthLabel->setText ("GEN " + juce::String (proc.getRebirthGeneration())
                                   + " / SLOT " + juce::String (proc.getRebirthActiveSlot() + 1)
                                   + " / CAPTURING " + juce::String (juce::roundToInt (proc.getRebirthProgress() * 100.0f)) + "%",
                               juce::dontSendNotification);
    else
        rebirthLabel->setText ("GEN " + juce::String (proc.getRebirthGeneration())
                                   + " / SLOT " + juce::String (proc.getRebirthActiveSlot() + 1)
                                   + (proc.hasRebirthMaterial() ? " / READY" : " / EMPTY"),
                               juce::dontSendNotification);
}

// ---------------------------------------------------------------------------
// MUTATION
// ---------------------------------------------------------------------------
MutationView::MutationView (ACNAAudioProcessor& processor)
    : proc (processor),
      lfoShape (processor.getApvts(), param::lfoShape, "Shape"),
      lfoDest (processor.getApvts(), param::lfoDest, "Destination"),
      msegDest (processor.getApvts(), param::msegDest, "Destination"),
      randomDest (processor.getApvts(), param::randomDest, "Destination"),
      voiceMode (processor.getApvts(), param::voiceMode, "Voice Mode"),
      lfoKnobs (processor.getApvts(),
                { { param::lfoRate, "Rate" }, { param::lfoDepth, "Depth" } }, 2),
      msegKnobs (processor.getApvts(),
                 { { param::msegRate, "Rate" }, { param::msegDepth, "Depth" } }, 2),
      randomKnobs (processor.getApvts(),
                   { { param::randomRate, "Rate" },
                     { param::randomDepth, "Depth" },
                     { param::randomSmooth, "Smooth" } },
                   3),
      envKnobs (processor.getApvts(),
                { { param::ampAttack, "Attack" },
                  { param::ampDecay, "Decay" },
                  { param::ampSustain, "Sustain" },
                  { param::ampRelease, "Release" },
                  { param::glideTime, "Glide" } },
                5)
{
    addAndMakeVisible (lfoPanel);
    addAndMakeVisible (msegPanel);
    addAndMakeVisible (randomPanel);
    addAndMakeVisible (envPanel);

    lfoPanel.setAccentColour (ParacosmLookAndFeel::cyan);
    msegPanel.setAccentColour (ParacosmLookAndFeel::violet);
    randomPanel.setAccentColour (ParacosmLookAndFeel::magenta);
    envPanel.setAccentColour (ParacosmLookAndFeel::amber);

    addAndMakeVisible (lfoShape);
    addAndMakeVisible (lfoDest);
    addAndMakeVisible (msegDest);
    addAndMakeVisible (randomDest);
    addAndMakeVisible (voiceMode);
    addAndMakeVisible (lfoKnobs);
    addAndMakeVisible (msegKnobs);
    addAndMakeVisible (randomKnobs);
    addAndMakeVisible (envKnobs);
}

void MutationView::resized()
{
    auto area = getLocalBounds().reduced (14);
    auto top = area.removeFromTop (juce::jmax (260, area.getHeight() * 48 / 100));

    const int column = top.getWidth() / 3;
    lfoPanel.setBounds (top.removeFromLeft (column - 8));
    top.removeFromLeft (12);
    msegPanel.setBounds (top.removeFromLeft (column - 8));
    top.removeFromLeft (12);
    randomPanel.setBounds (top);

    area.removeFromTop (12);
    envPanel.setBounds (area);

    auto lfo = contentOf (lfoPanel);
    lfoShape.setBounds (lfo.removeFromTop (38).removeFromLeft (150));
    lfoDest.setBounds (lfo.removeFromTop (38));
    lfoKnobs.setBounds (lfo.withTrimmedTop (6));

    auto mseg = contentOf (msegPanel);
    msegDest.setBounds (mseg.removeFromTop (38));
    msegKnobs.setBounds (mseg.withTrimmedTop (6));

    auto random = contentOf (randomPanel);
    randomDest.setBounds (random.removeFromTop (38));
    randomKnobs.setBounds (random.withTrimmedTop (6));

    auto env = contentOf (envPanel);
    voiceMode.setBounds (env.removeFromBottom (38).removeFromLeft (230));
    envKnobs.setBounds (env);
}

// ---------------------------------------------------------------------------
// SUBCORE
// ---------------------------------------------------------------------------
SubcoreView::SubcoreView (ACNAAudioProcessor& processor)
    : proc (processor),
      waveChoice (processor.getApvts(), param::subWave, "Waveform"),
      voiceKnobs (processor.getApvts(),
                  { { param::subOctave, "Octave" },
                    { param::subLevel, "Level" },
                    { param::subPitchOffset, "Pitch" },
                    { param::subGlide, "Glide" },
                    { param::subDrive, "Drive" },
                    { param::subBendRange, "Bend Range" } },
                  3),
      envKnobs (processor.getApvts(),
                { { param::subAttack, "Attack" },
                  { param::subDecay, "Decay" },
                  { param::subSustain, "Sustain" },
                  { param::subRelease, "Release" } },
                4),
      monoToggle (processor.getApvts(), param::subMono, "Mono output"),
      phaseToggle (processor.getApvts(), param::subPhaseReset, "Phase reset"),
      followPitchToggle (processor.getApvts(), param::subFollowPitch, "Follow MIDI pitch"),
      followGateToggle (processor.getApvts(), param::subFollowGate, "Follow gate / retrigger"),
      followBendToggle (processor.getApvts(), param::subFollowBend, "Follow pitch bend")
{
    addAndMakeVisible (voicePanel);
    addAndMakeVisible (envPanel);
    addAndMakeVisible (followPanel);

    voicePanel.setAccentColour (ParacosmLookAndFeel::cyan);
    envPanel.setAccentColour (ParacosmLookAndFeel::lime);
    followPanel.setAccentColour (ParacosmLookAndFeel::amber);

    addAndMakeVisible (waveChoice);
    addAndMakeVisible (voiceKnobs);
    addAndMakeVisible (envKnobs);
    addAndMakeVisible (monoToggle);
    addAndMakeVisible (phaseToggle);
    addAndMakeVisible (followPitchToggle);
    addAndMakeVisible (followGateToggle);
    addAndMakeVisible (followBendToggle);

    authorityLabel = makeInfoLabel (
        "PITCH AUTHORITY: MIDI / EVENT BUS.\n"
        "AUDIO-DERIVED PITCH IS OFF IN PHASE 0.\n"
        "SUBCORE NEVER INHERITS DISTORTION,\n"
        "SPECTRAL MOVEMENT OR RANDOM PITCH.",
        10.0f, ParacosmLookAndFeel::accentDim);
    authorityLabel->setJustificationType (juce::Justification::topLeft);
    addAndMakeVisible (*authorityLabel);
}

void SubcoreView::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().reduced (14);
    g.setColour (ParacosmLookAndFeel::accent.withAlpha (0.05f));
    g.fillRoundedRectangle (area.toFloat(), 4.0f);
}

void SubcoreView::resized()
{
    auto area = getLocalBounds().reduced (14);
    voicePanel.setBounds (area.removeFromLeft (area.getWidth() * 52 / 100 - 6));
    area.removeFromLeft (12);

    envPanel.setBounds (area.removeFromTop (area.getHeight() / 2 - 6));
    area.removeFromTop (12);
    followPanel.setBounds (area);

    auto voice = contentOf (voicePanel);
    waveChoice.setBounds (voice.removeFromTop (38).removeFromLeft (230));
    voice.removeFromTop (6);
    auto toggleRow = voice.removeFromBottom (58);
    monoToggle.setBounds (toggleRow.removeFromTop (26));
    toggleRow.removeFromTop (4);
    phaseToggle.setBounds (toggleRow.removeFromTop (26));
    voiceKnobs.setBounds (voice);

    envKnobs.setBounds (contentOf (envPanel));

    auto follow = contentOf (followPanel);
    followPitchToggle.setBounds (follow.removeFromTop (26));
    follow.removeFromTop (4);
    followGateToggle.setBounds (follow.removeFromTop (26));
    follow.removeFromTop (4);
    followBendToggle.setBounds (follow.removeFromTop (26));
    follow.removeFromTop (8);
    authorityLabel->setBounds (follow);
}

// ---------------------------------------------------------------------------
// DNA
// ---------------------------------------------------------------------------
DnaView::DnaView (ACNAAudioProcessor& processor)
    : proc (processor),
      mutationKnobs (processor.getApvts(), { { param::dnaMutate, "Amount" } }, 1)
{
    addAndMakeVisible (identityPanel);
    addAndMakeVisible (mutationPanel);
    addAndMakeVisible (mutationKnobs);

    identityPanel.setAccentColour (ParacosmLookAndFeel::violet);
    mutationPanel.setAccentColour (ParacosmLookAndFeel::magenta);
    addAndMakeVisible (mutateButton);
    addAndMakeVisible (dnaButton);
    addAndMakeVisible (captureButton);
    addAndMakeVisible (donorBox);
    addAndMakeVisible (blendSlider);
    addAndMakeVisible (crossbreedButton);
    addAndMakeVisible (savePatchButton);
    addAndMakeVisible (loadPatchButton);

    mutateButton.onClick = [this] { proc.mutatePatch(); };
    dnaButton.onClick = [this] { proc.generateDna(); };
    captureButton.onClick = [this] { proc.reconstructNow(); };

    for (int i = 0; i < proc.getNumPresets(); ++i)
        donorBox.addItem (proc.getPresetName (i), i + 1);
    donorBox.setSelectedItemIndex (juce::jmin (1, proc.getNumPresets() - 1), juce::dontSendNotification);

    blendSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    blendSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 54, 16);
    blendSlider.setRange (0.0, 1.0, 0.01);
    blendSlider.setValue (0.5, juce::dontSendNotification);

    crossbreedButton.onClick = [this] {
        const int donor = donorBox.getSelectedItemIndex();
        if (donor >= 0)
            proc.crossbreedPatch (donor, (float) blendSlider.getValue());
    };

    savePatchButton.onClick = [this] {
        const auto defaultFile = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                                     .getChildFile ("ACNA PARACOSM.paracosm");
        fileChooser = std::make_unique<juce::FileChooser> ("Save ACNA PARACOSM patch", defaultFile, "*.paracosm");
        fileChooser->launchAsync (juce::FileBrowserComponent::saveMode
                                      | juce::FileBrowserComponent::canSelectFiles,
                                  [this] (const juce::FileChooser& chooser) {
                                      auto file = chooser.getResult();
                                      if (file != juce::File {})
                                          proc.savePatchToFile (file.withFileExtension (".paracosm"));
                                  });
    };

    loadPatchButton.onClick = [this] {
        const auto defaultFile = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
        fileChooser = std::make_unique<juce::FileChooser> ("Load ACNA PARACOSM patch", defaultFile, "*.paracosm");
        fileChooser->launchAsync (juce::FileBrowserComponent::openMode
                                      | juce::FileBrowserComponent::canSelectFiles,
                                  [this] (const juce::FileChooser& chooser) {
                                      auto file = chooser.getResult();
                                      if (file != juce::File {})
                                          proc.loadPatchFromFile (file);
                                  });
    };

    patchLabel = makeInfoLabel ("PATCH", 16.0f, ParacosmLookAndFeel::text, true);
    codeLabel = makeInfoLabel ("DNA", 22.0f, ParacosmLookAndFeel::accent, true);
    materialLabel = makeInfoLabel ("NO MATERIAL", 10.0f, ParacosmLookAndFeel::textDim);
    statusLabel = makeInfoLabel ("READY", 10.0f, ParacosmLookAndFeel::accentDim);
    graphLabel = makeInfoLabel ("GRAPH", 10.0f, ParacosmLookAndFeel::textDim);
    explanation = makeInfoLabel (
        "SONIC DNA IS A STRUCTURED SNAPSHOT OF THE PATCH,\n"
        "NOT A MODEL-DERIVED LABEL.\n\n"
        "MUTATION PERTURBS A CURATED TIMBRE SET WHILE\n"
        "PRESERVING ROUTING, VOICE MODE AND OUTPUT SAFETY.\n\n"
        "CROSSBREED BLENDS TIMBRE, ENVELOPE, MODULATION\n"
        "AND FX TOWARDS A DONOR PATCH; STRUCTURAL AND\n"
        "OUTPUT-SAFETY PARAMETERS ARE PRESERVED.\n\n"
        "CAPTURED MATERIAL IS REFERENCED BY METADATA AND IS\n"
        "NOT SILENTLY EMBEDDED IN EVERY PRESET.",
        10.0f, ParacosmLookAndFeel::textDim);
    explanation->setJustificationType (juce::Justification::topLeft);

    addAndMakeVisible (*patchLabel);
    addAndMakeVisible (*codeLabel);
    addAndMakeVisible (*materialLabel);
    addAndMakeVisible (*statusLabel);
    addAndMakeVisible (*graphLabel);
    addAndMakeVisible (*explanation);

    patchLabel->setText (proc.getPatchName(), juce::dontSendNotification);
    codeLabel->setText (proc.getDnaCode(), juce::dontSendNotification);
    materialLabel->setText (proc.getMaterialStatus(), juce::dontSendNotification);
    statusLabel->setText (proc.getStatusText(), juce::dontSendNotification);
    graphLabel->setText ("GRAPH " + proc.getGraphStatus(), juce::dontSendNotification);

    startTimerHz (8);
}

void DnaView::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().reduced (14);
    g.setColour (ParacosmLookAndFeel::violet.withAlpha (0.05f));
    g.fillRoundedRectangle (area.toFloat(), 4.0f);
}

void DnaView::resized()
{
    auto area = getLocalBounds().reduced (14);
    identityPanel.setBounds (area.removeFromLeft (area.getWidth() * 58 / 100 - 6));
    area.removeFromLeft (12);
    mutationPanel.setBounds (area);

    auto id = contentOf (identityPanel).reduced (8);
    patchLabel->setBounds (id.removeFromTop (30));
    codeLabel->setBounds (id.removeFromTop (40));
    materialLabel->setBounds (id.removeFromTop (24));
    statusLabel->setBounds (id.removeFromTop (24));
    graphLabel->setBounds (id.removeFromTop (24));
    explanation->setBounds (id.withTrimmedTop (16));

    auto mut = contentOf (mutationPanel).reduced (8);
    mutationKnobs.setBounds (mut.removeFromTop (100));
    mutateButton.setBounds (mut.removeFromTop (30).removeFromLeft (190));
    mut.removeFromTop (8);
    dnaButton.setBounds (mut.removeFromTop (30).removeFromLeft (190));
    mut.removeFromTop (8);
    captureButton.setBounds (mut.removeFromTop (30).removeFromLeft (190));
    mut.removeFromTop (10);
    donorBox.setBounds (mut.removeFromTop (28).removeFromLeft (220));
    mut.removeFromTop (4);
    blendSlider.setBounds (mut.removeFromTop (24).removeFromLeft (220));
    mut.removeFromTop (6);
    crossbreedButton.setBounds (mut.removeFromTop (30).removeFromLeft (190));
    mut.removeFromTop (8);
    auto fileRow = mut.removeFromTop (28);
    savePatchButton.setBounds (fileRow.removeFromLeft (fileRow.getWidth() / 2 - 4));
    fileRow.removeFromLeft (8);
    loadPatchButton.setBounds (fileRow.removeFromLeft (190));
}

void DnaView::timerCallback()
{
    patchLabel->setText (proc.getPatchName(), juce::dontSendNotification);
    codeLabel->setText (proc.getDnaCode(), juce::dontSendNotification);
    materialLabel->setText (proc.getMaterialStatus(), juce::dontSendNotification);
    statusLabel->setText (proc.getStatusText(), juce::dontSendNotification);
    graphLabel->setText ("GRAPH " + proc.getGraphStatus(), juce::dontSendNotification);
}
} // namespace acna
