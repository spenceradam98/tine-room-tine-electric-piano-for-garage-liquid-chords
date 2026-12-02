#include "Presets.h"

#include <utility>

namespace tr
{
std::array<float, NumParams> defaultValues()
{
    std::array<float, NumParams> v {};
    const auto* d = paramDefs();
    for (int i = 0; i < NumParams; ++i) v[(size_t) i] = d[i].def;
    return v;
}

namespace
{
Preset make (const char* name, std::initializer_list<std::pair<P, float>> overrides)
{
    Preset p { name, defaultValues() };
    for (const auto& o : overrides) p.values[(size_t) o.first] = o.second;
    return p;
}
} // namespace

const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> list = {
        make ("Tine Room", {}),
        make ("Two-Step Ninths",  { { Hardness, 0.25f }, { Pickup, 0.3f }, { Bark, 0.35f }, { Decay, 6 }, { Release, 350 },
                                    { TremRate, 3.6f }, { TremDepth, 0.35f }, { Tone, 5500 }, { Width, 0.7f } }),
        make ("Liquid Glass",     { { Hardness, 0.45f }, { Pickup, 0.1f }, { Bark, 0.2f }, { Decay, 8 }, { Release, 600 },
                                    { TremRate, 2.4f }, { TremDepth, 0.45f }, { Tone, 9000 }, { Width, 0.85f }, { Stretch, 3 } }),
        make ("Bark Bite",        { { Hardness, 0.6f }, { Pickup, 0.85f }, { Bark, 0.9f }, { Decay, 4 }, { Release, 180 },
                                    { TremDepth, 0.0f }, { AmpDrive, 0.55f }, { Tone, 6500 }, { Width, 0.4f } }),
        make ("Bell Tower",       { { Hardness, 0.8f }, { Pickup, 0.0f }, { Bark, 0.15f }, { Decay, 10 }, { Release, 900 },
                                    { TremRate, 5.5f }, { TremDepth, 0.2f }, { Tone, 12000 }, { Width, 0.9f }, { Stretch, 4 } }),
        make ("Midnight Pan",     { { Hardness, 0.3f }, { Pickup, 0.35f }, { Bark, 0.4f }, { TremRate, 5.0f }, { TremDepth, 0.75f },
                                    { Tone, 6000 }, { Width, 0.8f } }),
        make ("Soft Felt",        { { Hardness, 0.05f }, { Pickup, 0.25f }, { Bark, 0.15f }, { Decay, 5 }, { Release, 450 },
                                    { TremDepth, 0.2f }, { Tone, 3800 }, { AmpDrive, 0.1f } }),
        make ("Dub Plate Keys",   { { Hardness, 0.4f }, { Pickup, 0.6f }, { Bark, 0.55f }, { Decay, 3 }, { Release, 120 },
                                    { TremRate, 1.6f }, { TremDepth, 0.25f }, { TremMode, 1 }, { AmpDrive, 0.4f }, { Tone, 3200 }, { Width, 0.3f } }),
        make ("Jazz Step",        { { Hardness, 0.35f }, { Pickup, 0.5f }, { Bark, 0.6f }, { Decay, 4.5f }, { Release, 220 },
                                    { TremRate, 4.8f }, { TremDepth, 0.3f }, { Tone, 7500 } }),
        make ("Amp Growl",        { { Hardness, 0.55f }, { Pickup, 1.0f }, { Bark, 1.0f }, { Decay, 3.5f }, { Release, 160 },
                                    { TremRate, 6.5f }, { TremDepth, 0.4f }, { TremMode, 1 }, { AmpDrive, 0.85f }, { Tone, 5000 }, { Output, -4 } }),
        make ("Vocal Bed",        { { Hardness, 0.15f }, { Pickup, 0.3f }, { Bark, 0.2f }, { Decay, 9 }, { Release, 800 },
                                    { TremRate, 2.8f }, { TremDepth, 0.3f }, { Tone, 4200 }, { Width, 0.75f } }),
        make ("Rave Rain",        { { Hardness, 0.7f }, { Pickup, 0.2f }, { Bark, 0.45f }, { Decay, 2.5f }, { Release, 140 },
                                    { TremRate, 9.0f }, { TremDepth, 0.5f }, { Tone, 11000 }, { Width, 1.0f }, { Stretch, 5 } }),
        make ("Mono Stage",       { { Hardness, 0.4f }, { Pickup, 0.55f }, { Bark, 0.5f }, { TremRate, 4.0f }, { TremDepth, 0.45f },
                                    { TremMode, 1 }, { AmpDrive, 0.3f }, { Width, 0.0f } }),
        make ("Warm Sub Room",    { { Hardness, 0.2f }, { Pickup, 0.45f }, { Bark, 0.3f }, { Decay, 12 }, { Release, 1200 },
                                    { TremRate, 1.2f }, { TremDepth, 0.5f }, { Tone, 2600 }, { Width, 0.6f }, { Stretch, 1 } }),
    };
    return list;
}
} // namespace tr
