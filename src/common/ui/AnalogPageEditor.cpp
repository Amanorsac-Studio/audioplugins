#include "AnalogPageEditor.h"
#include "ActivationView.h"
#include "AnalogWorkbench.h"
#include "common/licensing/Entitlement.h"

namespace amanorsac
{
namespace
{
/** Small, vector-drawn product assets, separate from controls and metering. */
class CharacterPanel final : public juce::Component
{
public:
    explicit CharacterPanel(juce::String product, juce::Colour tint) : id(std::move(product)), accent(tint)
    {
        setInterceptsMouseClicks(false, false);
    }
    void paint(juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced(1);
        g.setColour(juce::Colour(0xff16130f)); g.fillRoundedRectangle(r, 6);
        g.setColour(hw::cGold.withAlpha(0.45f)); g.drawRoundedRectangle(r, 6, 1);
        if (id == "A04")
        {
            const auto radius = juce::jmin(r.getHeight() * 0.32f, r.getWidth() * 0.2f);
            for (auto x : { r.getWidth() * 0.28f, r.getWidth() * 0.72f })
            {
                const auto c = juce::Point<float>(x, r.getCentreY() - 5);
                const auto disc = juce::Rectangle<float>(radius * 2, radius * 2).withCentre(c);
                g.setColour(juce::Colour(0xff101315)); g.fillEllipse(disc.expanded(4));
                juce::ColourGradient steel(juce::Colour(0xffafb6b8), c.x - radius, c.y - radius,
                                          juce::Colour(0xff555e63), c.x + radius, c.y + radius, false);
                g.setGradientFill(steel); g.fillEllipse(disc);
                g.setColour(juce::Colour(0xff303638)); g.drawEllipse(disc.reduced(4), 1);
                for (int i = 0; i < 5; ++i)
                {
                    auto p = hw::polar(c, static_cast<float>(i) * 72, radius * 0.56f);
                    g.setColour(juce::Colour(0xff171b1d));
                    g.fillEllipse(juce::Rectangle<float>(radius * 0.42f, radius * 0.42f).withCentre(p));
                }
                g.setColour(accent); g.fillEllipse(juce::Rectangle<float>(12, 12).withCentre(c));
            }
            g.setColour(accent.withAlpha(0.65f));
            g.drawLine(r.getWidth() * 0.28f, r.getHeight() - 24, r.getWidth() * 0.72f, r.getHeight() - 24, 2);
        }
        else if (id == "A05")
        {
            const auto tube = juce::Rectangle<float>(55, r.getHeight() * 0.65f).withCentre(r.getCentre());
            juce::ColourGradient glass(juce::Colour(0xff42484a), tube.getX(), tube.getY(), juce::Colour(0xff20272a), tube.getRight(), tube.getY(), false);
            g.setGradientFill(glass); g.fillRoundedRectangle(tube, 24);
            g.setColour(juce::Colour(0xff687174)); g.drawRoundedRectangle(tube, 24, 1);
            g.setColour(accent.withAlpha(0.2f)); g.fillRoundedRectangle(tube.reduced(10), 18);
            for (int i = -2; i <= 2; ++i)
            {
                g.setColour(accent.withAlpha(0.8f));
                g.drawLine(tube.getCentreX() + i * 5.0f, tube.getY() + 24, tube.getCentreX() + i * 5.0f, tube.getBottom() - 20, 1);
            }
        }
        else
        {
            const auto plate = r.reduced(28, 24);
            juce::ColourGradient steel(juce::Colour(0xff868d92), plate.getX(), plate.getY(), juce::Colour(0xff3e474d), plate.getRight(), plate.getBottom(), false);
            g.setGradientFill(steel); g.fillRoundedRectangle(plate, 3);
            g.setColour(juce::Colours::white.withAlpha(0.08f));
            for (float y = plate.getY() + 4; y < plate.getBottom(); y += 4)
                g.drawLine(plate.getX() + 3, y, plate.getRight() - 3, y, 0.5f);
            g.setColour(accent.withAlpha(0.6f));
            for (int i = 0; i < 4; ++i)
            {
                const auto x = plate.getX() + (i + 0.5f) * plate.getWidth() / 4;
                g.drawLine(x, r.getY() + 8, x, plate.getY(), 1);
                g.drawLine(x, plate.getBottom(), x, r.getBottom() - 8, 1);
            }
        }
    }
private:
    juce::String id;
    juce::Colour accent;
};
}

class AnalogPageEditor::Surface final : public hw::AnalogWorkbench
{
public:
    explicit Surface(ProductHost owner) : AnalogWorkbench(std::move(owner))
    {
        rails();
        const auto id = host.spec->id;
        if (id == "A02") buildIron();
        else if (id == "A03") buildConsole();
        else if (id == "A04") buildTape();
        else if (id == "A05") buildValve();
        else if (id == "A06") buildFet();
        else if (id == "A07") buildOpto();
        else if (id == "A08") buildVca();
        else if (id == "A09") buildPassive();
        else buildPlate();
        finish();
    }

private:
    void artwork(juce::Rectangle<int> bounds)
    {
        character = std::make_unique<CharacterPanel>(host.spec->id, accent);
        character->setBounds(bounds); addAndMakeVisible(*character);
    }

    void buildIron()
    {
        panel({ 232, 112, 976, 302 }, "TRANSFORMER STAGE");
        control("drive", "DRIVE", 356, 270, 86);
        control("saturation", "SATURATION", 588, 270, 86);
        choices("transformer", "TRANSFORMER", { 770, 256, 388, 44 }, { "A", "B", "C" });
        panel({ 232, 434, 976, 402 }, "TONE / LOADING");
        control("low_tone", "LOW TONE", 372, 602, 82);
        control("high_tone", "HIGH TONE", 616, 602, 82);
        choices("impedance", "IMPEDANCE", { 790, 572, 364, 44 }, { "LOW", "MEDIUM", "HIGH" });
        choices("stereo_mode", "CHANNEL MODE", { 790, 726, 364, 44 }, { "L / R", "M / S" });
    }

    void buildConsole()
    {
        panel({ 232, 112, 976, 286 }, "CHANNEL STAGE");
        control("drive", "PREAMP DRIVE", 370, 260, 76);
        control("bus_color", "BUS COLOR", 634, 260, 76);
        choices("stereo_mode", "CHANNEL MODE", { 832, 232, 330, 42 }, { "STEREO", "DUAL", "M / S" });
        toggle("noise", "ANALOG NOISE", { 866, 324, 264, 40 });
        panel({ 232, 418, 976, 418 }, "EQUALIZER");
        toggle("eq_in", "EQ IN", { 1056, 436, 124, 36 });
        control("low", "LOW GAIN", 374, 610, 86, hw::cLow);
        control("mid_freq", "MID FREQUENCY", 720, 548, 72, hw::cMid);
        control("mid", "MID GAIN", 720, 724, 72, hw::cMid);
        control("high", "HIGH GAIN", 1064, 610, 86, hw::cHighMid);
    }

    void buildTape()
    {
        panel({ 232, 112, 976, 250 }, "TAPE TRANSPORT");
        artwork({ 258, 164, 310, 170 });
        choices("formula", "FORMULA", { 622, 230, 530, 42 });
        choices("speed", "TAPE SPEED", { 622, 304, 530, 36 });
        panel({ 232, 382, 976, 454 }, "TAPE CHARACTER");
        control("bias", "BIAS", 350, 516, 66);
        control("saturation", "SATURATION", 590, 516, 66);
        control("head_bump", "HEAD BUMP", 830, 516, 66);
        control("hf_rolloff", "HF ROLLOFF", 1070, 516, 66);
        control("wow", "WOW", 350, 710, 66);
        control("flutter", "FLUTTER", 590, 710, 66);
        control("hiss", "HISS", 830, 710, 66);
        label("7.5 / 15 / 30 IPS", 954, 716, 232, 14, hw::cMuted);
    }

    void buildValve()
    {
        panel({ 232, 112, 976, 274 }, "VALVE STAGE");
        artwork({ 256, 174, 216, 180 });
        choices("topology", "TOPOLOGY", { 502, 246, 386, 44 });
        control("pre_emphasis", "PRE EMPHASIS", 988, 266, 58);
        control("post_emphasis", "POST EMPHASIS", 1132, 266, 58);
        panel({ 232, 406, 976, 430 }, "HARMONIC CHARACTER");
        control("drive", "DRIVE", 388, 548, 76);
        control("bias", "BIAS", 720, 548, 76);
        control("density", "DENSITY", 1052, 548, 76);
        control("harmonic_balance", "EVEN / ODD", 388, 736, 64, hw::cHighMid);
        control("tone", "TONE", 720, 736, 64);
        label("SOFT CLIP", 954, 680, 196, 16);
        toggle("soft_clip", "SOFT CLIP", { 972, 718, 160, 44 });
    }

    void compressionMeter()
    {
        panel({ 232, 112, 976, 254 }, "DYNAMICS");
        reduction({ 476, 154, 488, 190 });
        label("GAIN CONTROL", 250, 210, 202, 14, hw::cMuted);
        label("STEREO", 986, 210, 202, 14, hw::cMuted);
    }

    void buildFet()
    {
        compressionMeter();
        panel({ 232, 386, 976, 272 }, "FET RESPONSE");
        control("attack", "ATTACK", 350, 526, 86);
        control("release", "RELEASE", 590, 526, 86);
        control("makeup", "MAKEUP", 830, 526, 86);
        control("saturation", "SATURATION", 1070, 526, 86);
        panel({ 232, 678, 976, 158 });
        choices("ratio", "RATIO", { 270, 752, 900, 44 }, { "2:1", "4:1", "8:1", "12:1", "20:1", "ALL" });
    }

    void buildOpto()
    {
        compressionMeter();
        panel({ 232, 386, 976, 268 }, "OPTO RESPONSE");
        control("peak_reduction", "PEAK REDUCTION", 390, 526, 86);
        control("gain", "MAKEUP GAIN", 720, 526, 86);
        control("release", "RELEASE", 1050, 526, 86);
        panel({ 232, 674, 976, 162 });
        choices("response", "RESPONSE", { 270, 752, 320, 42 }, { "FAST", "SLOW" });
        control("saturation", "TUBE COLOR", 790, 748, 54);
        control("stereo_link", "STEREO LINK", 1080, 748, 54);
    }

    void buildVca()
    {
        compressionMeter();
        panel({ 232, 386, 976, 268 }, "VCA RESPONSE");
        control("threshold", "THRESHOLD", 350, 526, 82);
        control("attack", "ATTACK", 590, 526, 82);
        control("release", "RELEASE", 830, 526, 82);
        control("makeup", "MAKEUP", 1070, 526, 82);
        panel({ 232, 674, 976, 162 });
        choices("ratio", "RATIO", { 260, 724, 450, 38 }, { "1.5:1", "2:1", "4:1", "10:1" });
        choices("knee", "KNEE", { 752, 724, 222, 38 }, { "HARD", "SOFT" });
        toggle("auto_release", "AUTO RELEASE", { 376, 784, 218, 34 });
        control("stereo_link", "STEREO LINK", 1090, 748, 54);
    }

    void buildPassive()
    {
        panel({ 232, 112, 310, 556 }, "LOW");
        panel({ 564, 112, 310, 556 }, "MID PRESENCE");
        panel({ 896, 112, 312, 556 }, "HIGH");
        control("low_freq", "FREQUENCY", 386, 282, 82, hw::cLow);
        control("low_boost", "BOOST", 308, 514, 62, hw::cLow);
        control("low_cut", "CUT", 466, 514, 62, hw::cLow);
        control("mid_freq", "FREQUENCY", 720, 282, 82, hw::cMid);
        control("mid_gain", "GAIN", 720, 514, 82, hw::cMid);
        control("high_freq", "FREQUENCY", 1052, 282, 82, hw::cHighMid);
        control("high_boost", "BOOST", 974, 514, 62, hw::cHighMid);
        control("high_cut", "CUT", 1132, 514, 62, hw::cHighMid);
        panel({ 232, 688, 976, 148 });
        choices("output_stage", "OUTPUT STAGE", { 270, 758, 366, 42 }, { "TUBE", "SOLID" });
        control("drive", "DRIVE", 822, 748, 54);
        label("INDEPENDENT BOOST / CUT", 932, 756, 256, 13, hw::cMuted);
    }

    void buildPlate()
    {
        panel({ 232, 112, 976, 214 }, "PLATE CHAMBER");
        artwork({ 258, 158, 468, 142 });
        choices("plate", "PLATE CHARACTER", { 778, 222, 390, 44 }, { "A", "B", "C", "D" });
        panel({ 232, 346, 976, 326 });
        control("pre_delay", "PRE DELAY", 350, 436, 58);
        control("decay", "DECAY", 590, 436, 58);
        control("damp", "DAMPING", 830, 436, 58);
        control("bass_cut", "BASS CUT", 1070, 436, 58);
        control("drive", "DRIVE", 350, 590, 58);
        control("crosstalk", "CROSSTALK", 590, 590, 58);
        control("noise", "ANALOG NOISE", 830, 590, 58);
        control("width", "WIDTH", 1070, 590, 58);
        panel({ 232, 692, 976, 144 });
        choices("era", "ERA", { 260, 760, 252, 40 }, { "MODERN", "VINTAGE" });
        choices("tension", "TENSION", { 550, 760, 392, 40 }, { "LOW", "STANDARD", "HIGH" });
        control("treble", "TREBLE", 1090, 752, 48);
    }

    std::unique_ptr<CharacterPanel> character;
};

std::unique_ptr<juce::Component> AnalogPageEditor::createSurface(ProductHost host) { return std::make_unique<Surface>(std::move(host)); }
juce::Rectangle<float> AnalogPageEditor::surfaceSize(const juce::String&) { return { hw::AnalogWorkbench::width, hw::AnalogWorkbench::height }; }

AnalogPageEditor::AnalogPageEditor(juce::AudioProcessor& owner, ProductHost host)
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
AnalogPageEditor::~AnalogPageEditor() = default;
void AnalogPageEditor::paint(juce::Graphics& g) { g.fillAll(juce::Colour(0xff141719)); }
void AnalogPageEditor::resized()
{
    if (gate != nullptr) gate->setBounds(getLocalBounds());
    surface->setTransform(juce::AffineTransform::scale(static_cast<float>(getWidth()) / hw::AnalogWorkbench::width));
    surface->setTopLeftPosition(0, 0);
}
}
