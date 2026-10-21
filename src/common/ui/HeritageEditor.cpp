#include "HeritageEditor.h"
#include "ActivationView.h"
#include "AnalogWorkbench.h"
#include "common/licensing/Entitlement.h"

namespace amanorsac
{
class HeritageEditor::Surface final : public hw::AnalogWorkbench
{
public:
    explicit Surface(ProductHost owner) : AnalogWorkbench(std::move(owner))
    {
        rails(true);
        const std::array<juce::String, 5> ids { "low", "lowmid", "mid", "highmid", "high" };
        const std::array<juce::String, 5> names { "LOW", "LOW MID", "MID", "HIGH MID", "HIGH" };
        const std::array<juce::Colour, 5> colours { hw::cLow, hw::cLowMid, hw::cMid, hw::cHighMid, hw::cHigh };
        for (int i = 0; i < 5; ++i)
        {
            const auto x = 232 + i * 197;
            panel({ x, 112, 188, 560 }, names[static_cast<size_t>(i)]);
            const auto prefix = "band." + ids[static_cast<size_t>(i)];
            toggle(prefix + ".enabled", "IN", { x + 70, 164, 48, 32 });
            control(prefix + ".freq", "FREQUENCY", x + 94, 270, 64, colours[static_cast<size_t>(i)]);
            control(prefix + ".gain", "GAIN", x + 94, 432, 64, colours[static_cast<size_t>(i)]);
            control(prefix + (i == 4 ? ".slope" : ".q"), i == 4 ? "SLOPE" : "Q", x + 94, 588, 52, colours[static_cast<size_t>(i)]);
        }
        panel({ 232, 680, 976, 156 });
        toggle("eq_in", "EQ IN", { 252, 780, 198, 36 });
        choices("filter_slope", "FILTER SLOPE", { 252, 716, 198, 36 }, { "18 dB", "24 dB" });
        control("lpf", "LOW PASS", 524, 756, 44);
        choices("character", "CHARACTER", { 608, 716, 264, 36 }, { "CLEAN", "CONSOLE", "TUBE", "TAPE" });
        control("drive", "DRIVE", 924, 756, 44);
        choices("auto_gain", "AUTO GAIN", { 988, 716, 198, 36 }, { "OFF", "ON" });
        choices("oversampling", "OVERSAMPLE", { 988, 792, 198, 36 }, { "OFF", "2x", "4x" });
        choices("stereo_mode", "", { 608, 780, 264, 36 }, { "L / R", "M / S" });
        finish();
    }
};

std::unique_ptr<juce::Component> HeritageEditor::createSurface(ProductHost host) { return std::make_unique<Surface>(std::move(host)); }
juce::Rectangle<float> HeritageEditor::surfaceSize() { return { hw::AnalogWorkbench::width, hw::AnalogWorkbench::height }; }

HeritageEditor::HeritageEditor(juce::AudioProcessor& owner, ProductHost host)
    : AudioProcessorEditor(owner), surface(std::make_unique<Surface>(std::move(host)))
{
    addAndMakeVisible(*surface);
    gate = std::make_unique<ActivationView>(owner.getName(), [this] { if (gate != nullptr) gate->setVisible(false); });
    addAndMakeVisible(*gate);
   #if AMANORSAC_LICENSING_ENABLED
    gate->setVisible(! licensing::LicenseClient::getInstance().isLicensed());
   #else
    gate->setVisible(false);
   #endif
    setResizable(true, true);
    setResizeLimits(1008, 630, 1920, 1200);
    getConstrainer()->setFixedAspectRatio(1.6);
    setSize(1200, 750);
}
HeritageEditor::~HeritageEditor() = default;
void HeritageEditor::paint(juce::Graphics& g) { g.fillAll(juce::Colour(0xff141719)); }
void HeritageEditor::resized()
{
    if (gate != nullptr) gate->setBounds(getLocalBounds());
    surface->setTransform(juce::AffineTransform::scale(static_cast<float>(getWidth()) / hw::AnalogWorkbench::width));
    surface->setTopLeftPosition(0, 0);
}
}
