// GUNMAN – factory presets. Each one starts from the defaults and overrides a few values.
// Floats are plain values; choices are item indices; bools 0/1; strings are library selections.
#pragma once
#include <juce_core/juce_core.h>
#include <vector>
#include <utility>

namespace gun
{
struct FactoryPreset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;
    std::vector<std::pair<const char*, const char*>> samples;
};

// choice indices: dist modes 0 TANH 1 HARD CLIP 2 FOLD 3 SINE FOLD 4 RECTIFY 5 TUBE 6 CRUSH
//                 fm shape 0 SINE 1 TRI 2 SAW 3 SQUARE · filter 0 LP 1 BP 2 HP 3 NOTCH 4 PEAK · vowels 0 UH>I 1 A>O 2 I>U 3 O>A 4 U>A
inline const std::vector<FactoryPreset>& factoryPresets()
{
    static const std::vector<FactoryPreset> p {
        { "Hollow Point", {}, {} },
        { "Anvil Cannon",
          { { "dAmode", 5 }, { "dAdrive", 14 }, { "cvMix", .65f }, { "mash", .7f }, { "sbDrive", 18 }, { "trLevel", .85f } },
          { { "inLib", "Body/Metal/body_metal_01.wav" }, { "trLib", "Transients/Anvil/anvil_forge_03.wav" }, { "cvIr", "IR/Metal/ir_anvil_01.wav" } } },
        { "Marimba Mauler",
          { { "on_sfFm", 1 }, { "sfFmShape", 2 }, { "sfFmRatio", 1 }, { "sfFmDepth", .5f }, { "on_sfFl", 1 }, { "sfFlType", 1 }, { "sfFlEnv", 3 },
            { "dAdrive", 12 }, { "cbMix", .5f }, { "mash", .65f } },
          { { "inLib", "Body/Marimba/body_marimba_03.wav" } } },
        { "Timpani Thunder",
          { { "length", 1.1f }, { "sbLevel", .8f }, { "sbPunch", 12 }, { "dAmode", 5 }, { "dAdrive", 16 }, { "ottDepth", .7f }, { "cvMix", .45f } },
          { { "inLib", "Body/Timpani/body_timpani_05.wav" }, { "cvIr", "IR/Organic/ir_chest_cavity_01.wav" } } },
        { "Glock Laser",
          { { "inTune", -24 }, { "peAmt", 36 }, { "peTime", 60 }, { "dAmode", 3 }, { "dAdrive", 6 }, { "dAmix", .5f }, { "on_rg", 1 }, { "rgFreq", 80 }, { "rgMix", .3f }, { "mash", .5f } },
          { { "inLib", "Body/Glockenspiel/body_glockenspiel_03.wav" }, { "cvIr", "IR/Synthetic/ir_fm_ping_01.wav" } } },
        { "Log Drum Riot",
          { { "on_gt", 1 }, { "gtChop", 16 }, { "nzSrc", 1 }, { "nzLevel", .25f }, { "dAmode", 1 }, { "dAdrive", 8 }, { "ottDepth", .75f }, { "ottTime", .1f }, { "mash", .8f } },
          { { "inLib", "Body/Log Drums/body_log_drums_02.wav" }, { "cvIr", "IR/Organic/ir_hollow_log_01.wav" } } },
        { "Scrap Yard",
          { { "cvMix", .7f }, { "on_dB", 1 }, { "dBmode", 6 }, { "dBdrive", 6 }, { "dBmix", .4f }, { "on_sfDs", 1 }, { "sfDsMode", 4 }, { "sfDsDrive", 10 } },
          { { "inLib", "Body/Metal/body_metal_05.wav" }, { "cvIr", "IR/Machine/ir_gun_chamber_01.wav" } } },
        { "Talking Shell",
          { { "on_fm", 1 }, { "fmVowel", 1 }, { "fmMix", .6f }, { "on_sfCv", 1 }, { "sfCvMix", .6f }, { "dAdrive", 12 } },
          { { "inLib", "Body/Hand Drums/body_hand_drums_03.wav" }, { "sfCvIr", "IR/Organic/ir_throat_tube_01.wav" } } },
        { "Clean Sub Gun",
          { { "on_dA", 0 }, { "ottDepth", .4f }, { "mash", .3f }, { "sbLevel", .85f }, { "cvMix", .35f }, { "clDrive", 2 } },
          { { "inLib", "Body/Xylophone/body_xylophone_02.wav" } } },
    };
    return p;
}
} // namespace gun
