#include "include/debug_controller.h"

namespace Steinberg {
namespace Vst {
namespace Afk {
//-----------------------------------------------------------------------------
const FUID Controller::cid (0x87654321, 0x87654321, 0x87654321, 0x87654321);
tresult PLUGIN_API Controller::initialize(FUnknown* context)
{
    tresult result = EditController::initialize(context);
    if (result != kResultOk)
        return result;
    //------------------------------------------------------------------------
    // Add parameters
    //------------------------------------------------------------------------
    // Voice Number Parameter (discrete)
    auto* voiceNumberParam = new Parameter(
        ParameterTags::kVoiceNumberTitle,
        kVoiceNumber,
        ParameterTags::kVoiceNumberUnits,
        kRootUnitId,
        ParameterTags::kVoiceNumberShort
    );
    voiceNumberParam->setStepCount(8);  // Explicitly mark as discrete with 8 steps
    voiceNumberParam->setUnitId(kRootUnitId);
    voiceNumberParam->setUnitName(ParameterTags::kVoiceNumberUnits);
    voiceNumberParam->setNormalizedDefault(indexToNormalized(kDefaultIndex, kMinIndex, kMaxIndex));
    voiceNumberParam->setFlags(ParameterInfo::kCanAutomate);
    parameters.addParameter(voiceNumberParam);
    return result;
}
tresult PLUGIN_API Controller::terminate()
{
    return EditController::terminate();
}

//------------------------------------------------------------------------
tresult PLUGIN_API Controller::setState(IBStream* state)
{
    if (!state) return kResultFalse;
    return kResultTrue;
}
//------------------------------------------------------------------------
tresult PLUGIN_API Controller::getState(IBStream* state)
{
    if (!state) return kResultFalse;
    // Save current parameter values
    FloatType voiceNumber =        getParamNormalized(kVoiceNumber);
    IBStreamer streamer(state, kLittleEndian);
    streamer.writeFloat(voiceNumber);
    return kResultTrue;
}
//------------------------------------------------------------------------
tresult PLUGIN_API Controller::setComponentState(IBStream* state)
{
    if (!state) return kResultFalse;
    // Read processor state and sync parameters
    IBStreamer streamer(state, kLittleEndian);
    FloatType savedVoiceNumber =        indexToNormalized(kDefaultIndex, kMinIndex, kMaxIndex);
    if (streamer.readDouble(savedVoiceNumber))
    {
        // Update controller parameters to match processor state
        setParamNormalized(kVoiceNumber, savedVoiceNumber);
    }
    return kResultTrue;
}
//------------------------------------------------------------------------
int32 PLUGIN_API Controller::getParameterCount()
{
    return kNumParameters;
}
//------------------------------------------------------------------------
tresult PLUGIN_API Controller::getParameterInfo(int32 paramIndex, ParameterInfo& info)
{
    switch (paramIndex)
    {
        case kVoiceNumber:
        {
            info.title = ParameterTags::kVoiceNumberTitle;
            info.units = ParameterTags::kVoiceNumberUnits;
            info.stepCount = 8;  // Explicitly set step count for discrete parameter
            info.flags = ParameterInfo::kCanAutomate;
            info.defaultNormalizedValue = indexToNormalized(kDefaultIndex, kMinIndex, kMaxIndex);
            info.unitId = kRootUnitId;
            return kResultTrue;
        }
        default:
            return kResultFalse;
    }
}
//------------------------------------------------------------------------
tresult PLUGIN_API Controller::getParamStringByValue(ParamID id, ParamValue valueNormalized, String128 string)
{
    Steinberg::UString ustr(string, 128);
    switch (id)
    {
        case kVoiceNumber:
        {
            float index = normalizedToIndex(valueNormalized, kMinIndex, kMaxIndex);
            int32_t voiceNum = static_cast<int32_t>(std::round(index));
            ustr.printInt(voiceNum);
            return kResultTrue;
        }
    }
    
    return EditController::getParamStringByValue(id, valueNormalized, string);
}
//------------------------------------------------------------------------
tresult PLUGIN_API Controller::getParamValueByString(ParamID id, TChar* string, ParamValue& valueNormalized)
{
    switch (id)
    {
        case kVoiceNumber:
        {
            Steinberg::ConstString wrapper(string, -1);
            int32_t value;
            if (wrapper.scanInt(value))
            {
                // Clamp to valid range
                value = std::clamp(value, static_cast<int32_t>(kMinIndex), static_cast<int32_t>(kMaxIndex));
                valueNormalized = indexToNormalized(static_cast<FloatType>(value), kMinIndex, kMaxIndex);
                return kResultTrue;
            }
            break;
        }
    }
    return EditController::getParamValueByString(id, string, valueNormalized);
}
//------------------------------------------------------------------------
tresult PLUGIN_API Controller::getUnitInfo(int32 unitIndex, UnitInfo& info)
{
    if (unitIndex == 0)
    {
        info.id = kRootUnitId;
        info.parentUnitId = kNoParentUnitId;
        Steinberg::UString(info.name, 128).fromAscii("AFK");
        info.programListId = kNoProgramListId;
        return kResultTrue;
    }
    return kResultFalse;
}
}}} // namespaces