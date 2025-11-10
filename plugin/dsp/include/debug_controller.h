#pragma once
#include "public.sdk/source/vst/vsteditcontroller.h"

namespace Steinberg {
namespace Vst {
namespace Afk {
enum {
    kVoiceNumber = 0,
    kNumParameters
};
namespace ParameterTags {
    const Steinberg::Vst::String128 kVoiceNumberTitle = STR16("Voice Number");
    const Steinberg::Vst::String128 kVoiceNumberShort = STR16("VNum");
    const Steinberg::Vst::String128 kVoiceNumberUnits = STR16("1-8");
}
class Controller : public EditController {
public:
    Controller() {}
    ~Controller() {}
    static const FUID cid;
    tresult PLUGIN_API initialize(FUnknown* context) SMTG_OVERRIDE;
    tresult PLUGIN_API terminate() SMTG_OVERRIDE;
    static FUnknown* createInstance(void*) { return (IEditController*)new Controller(); }
    tresult PLUGIN_API setState(IBStream* state) SMTG_OVERRIDE;
    tresult PLUGIN_API getState(IBStream* state) SMTG_OVERRIDE;
    tresult PLUGIN_API setComponentState(IBStream* state) SMTG_OVERRIDE;
    int32 PLUGIN_API getParameterCount() SMTG_OVERRIDE;
    tresult PLUGIN_API getParameterInfo(int32 paramIndex, ParameterInfo& info) SMTG_OVERRIDE;
    tresult PLUGIN_API getParamStringByValue(ParamID id, ParamValue valueNormalized, String128 string) SMTG_OVERRIDE;
    tresult PLUGIN_API getParamValueByString(ParamID id, TChar* string, ParamValue& valueNormalized) SMTG_OVERRIDE;
    inline FloatType normalizedToIndex(ParamValue normalized, FloatType minIndex, FloatType maxIndex) const;
    inline ParamValue indexToNormalized(FloatType indexValue, FloatType minIndex, FloatType maxIndex) const;
    int32 PLUGIN_API getUnitCount() { return 1; }
    tresult PLUGIN_API getUnitInfo(int32 unitIndex, UnitInfo& info);
    static constexpr FloatType kDefaultIndex = 1.0;          // 1 by default
    static constexpr FloatType kMinIndex = 1.0;              // 1 minimum
    static constexpr FloatType kMaxIndex = 8.0;              // 8 maximum
};
// Index conversion methods
inline FloatType Controller::normalizedToIndex(ParamValue normalized, FloatType minIndex, FloatType maxIndex) const
{
    return std::abs(normalized * maxIndex);
}
inline ParamValue Controller::indexToNormalized(FloatType indexValue, FloatType minIndex, FloatType maxIndex) const
{
    return (indexValue - minIndex) / (maxIndex - minIndex);
}
}
}
}