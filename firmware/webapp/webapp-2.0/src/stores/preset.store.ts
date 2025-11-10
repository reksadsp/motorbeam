import {
  getNextScaleNote,
  getPreviousScaleNote,
  quantizeNote,
  ScaleName,
} from "@/helpers/scale.helpers"
import {
  calculatePadding,
  calculateSegmentWidth,
} from "@/helpers/segment.helpers"
import { AnimationType, Preset } from "@/models/preset.model"
import { CurveType, Segment } from "@/models/segment.model"
import {
  getSelectedBankNumber,
  getSelectedPresetNumber,
  getSelectedSegment,
  useSelectedBankNumber,
  useSelectedPresetNumber,
  useSelectedSegmentNumber,
  setSelectedSegment,
} from "@/stores/appState.store"
import {
  updatePreset,
  usePresetManagerStore,
} from "@/stores/presetManager.store"
import {
  CHOKE_CC_MAX,
  CHOKE_CC_MIN,
  CHOKE_NOTE_MAX,
  CHOKE_NOTE_MIN,
  DEFAULT_PRESET,
  DEFAULT_SEGMENT,
  MAX_CC,
  MAX_CHANNEL,
  MAX_NOTE,
  MAX_SEGMENTS,
  MIN_CC,
  MIN_CHANNEL,
  MIN_NOTE,
  MIN_NOTE_LENGTH,
  MAX_NOTE_LENGTH,
} from "../../constants"

// Extended ScaleName type that includes 'none'
type ExtendedScaleName = ScaleName | "none"

export interface PresetState {
  preset: Preset | null
}

// Helper function to ensure all state updates mark the preset as unsaved
function updateCurrentPreset(
  update: (state: PresetState) => Partial<PresetState>,
  saveState: boolean = true,
) {
  const selectedBankNumber = getSelectedBankNumber()
  const selectedPresetNumber = getSelectedPresetNumber()
  const currentPreset = getCurrentPreset()
  const u = update({ preset: currentPreset })

  // Ensure we are passing Partial<Preset> and handle potential undefined
  if (u.preset) {
    return updatePreset(selectedBankNumber, selectedPresetNumber, {
      ...u.preset,
      unsaved: saveState,
    })
  }
}

export function renamePreset(name: string) {
  updateCurrentPreset((state) => {
    if (!state.preset) return state
    state.preset = { ...state.preset, name }
    return state
  })
}

export function useCurrentSegment() {
  const currentSegment = useSelectedSegmentNumber()
  const presetIndex = useSelectedPresetNumber()
  const bank = useSelectedBankNumber()
  return usePresetManagerStore(
    (state) => state.banks[bank].presets[presetIndex].segments[currentSegment],
  )
}

export function useCurrentPreset() {
  const presetIndex = useSelectedPresetNumber()
  const bank = useSelectedBankNumber()
  return usePresetManagerStore(
    (state) => state.banks[bank].presets[presetIndex],
  )
}

export function setPreset(preset: Preset) {
  usePresetManagerStore.setState((state) => {
    const selectedBankNumber = getSelectedBankNumber()
    const selectedPresetNumber = getSelectedPresetNumber()
    state.banks[selectedBankNumber].presets[selectedPresetNumber] = preset
  })
}

export function getCurrentPreset() {
  const presetIndex = getSelectedPresetNumber()
  const bank = getSelectedBankNumber()
  return usePresetManagerStore.getState().banks[bank].presets[presetIndex]
}

type CreatePresetProps = {
  numSegments: number
  color: string
  constantChannel: boolean
  constantNote: boolean
  spacing: number
  startNote: number
  startChannel: number
}

export function calculatePositionsWithoutStore(
  segments: Segment[],
  spacing: number,
) {
  const numSegments = segments.length
  const padding = calculatePadding(numSegments, spacing)
  const paddingLeft = Math.floor(padding / 2)
  let startPosition = paddingLeft
  const segmentsCalculated = segments.map((s) => {
    const updatedSegment = {
      ...s,
      startPosition: startPosition,
    }
    startPosition += s.width + spacing
    return updatedSegment
  })
  return segmentsCalculated
}

export function calculatePositions() {
  updateCurrentPreset((state) => {
    if (!state.preset) {
      return state
    }
    const spacing = state.preset.spacing
    const numSegments = state.preset.segments.length
    const padding = calculatePadding(numSegments, spacing)
    const paddingLeft = Math.floor(padding / 2)
    let startPosition = paddingLeft
    const segments = state.preset!.segments.map((s) => {
      const updatedSegment = {
        ...s,
        startPosition: startPosition,
      }
      startPosition += s.width + spacing
      return updatedSegment
    })
    return { preset: { ...state.preset!, segments } }
  })
}

export function createPreset({
  numSegments = 4,
  color = "#000000",
  constantChannel = false,
  constantNote = false,
  spacing = 1,
  startNote = 127,
  startChannel = 1,
}: Partial<CreatePresetProps>) {
  const segments: Segment[] = []
  for (let i = 0; i < numSegments; i++) {
    const ch = constantChannel ? startChannel : startChannel + i
    const note = constantNote ? startNote : startNote + i

    segments.push({
      ...DEFAULT_SEGMENT,
      width: calculateSegmentWidth(numSegments, spacing),
      cc: 0,
      note: note,
      ch: ch,
      colorFront: color,
      colorBack: color,
    })
  }
  const segmentsCalculated = calculatePositionsWithoutStore(segments, spacing)

  updateCurrentPreset(() => ({
    preset: { ...DEFAULT_PRESET, segments: segmentsCalculated },
  }))
}

export function addSegment() {
  updateCurrentPreset((state) => {
    const numSegments = state.preset!.segments.length
    const spacing = state.preset!.spacing
    const baseWidth = calculateSegmentWidth(numSegments + 1, spacing)
    const selectedSegment = getSelectedSegment()

    if (baseWidth <= 0) {
      return state
    }

    const newSegment = {
      ...DEFAULT_SEGMENT,
      colorFront: state.preset!.segments[0].colorFront,
      colorBack: state.preset!.segments[0].colorBack,
      width: baseWidth,
      scalingOperations: [...state.preset!.scalingOperations],
    }

    const testSegments = state.preset!.segments.map((segment) => ({
      ...segment,
      scalingOperations: [...segment.scalingOperations],
    }))

    testSegments.splice(selectedSegment + 1, 0, newSegment)

    let wouldHaveInvalidWidth = false
    testSegments.forEach((s) => {
      s.width = baseWidth

      s.scalingOperations.forEach((op) => {
        switch (op) {
          case "increase":
            s.width += numSegments
            break
          case "decrease":
            s.width -= numSegments
            break
          case "passivelyIncrease":
            s.width += 1
            break
          case "passivelyDecrease":
            s.width -= 1
            break
        }
      })

      if (s.width <= 0) {
        wouldHaveInvalidWidth = true
      }
    })

    if (wouldHaveInvalidWidth) {
      return state
    }
    const segmentsCalculated = calculatePositionsWithoutStore(
      testSegments,
      state.preset!.spacing,
    )
    return {
      preset: { ...state.preset!, segments: segmentsCalculated },
      selectedSegment: selectedSegment + 1,
    }
  })
}

function updateSelectedSegment(update: (s: Segment) => Partial<Segment>) {
  console.debug("updating selected segment", getSelectedSegment())
  updateCurrentPreset((state) => {
    console.debug("updating selected segment", state.preset)
    const segments = state.preset!.segments.map((s, index) =>
      index === getSelectedSegment() ? { ...s, ...update(s) } : s,
    )
    return { preset: { ...state.preset!, segments } }
  })
}

export function increaseSelectedSegmentNote() {
  const preset = getCurrentPreset()
  updateSelectedSegment((s) => {
    if (preset.scaleName === "none") {
      return { note: Math.min(MAX_NOTE, s.note + 1) }
    } else {
      return {
        note: getNextScaleNote(s.note, preset.scaleName, preset.rootNote),
      }
    }
  })
}

export function decreaseSelectedSegmentNote() {
  const preset = getCurrentPreset()
  updateSelectedSegment((s) => {
    if (preset.scaleName === "none") {
      return { note: Math.max(MIN_NOTE, s.note - 1) }
    } else {
      return {
        note: getPreviousScaleNote(s.note, preset.scaleName, preset.rootNote),
      }
    }
  })
}
export function canIncreaseSelectedSegmentNote() {
  const preset = getCurrentPreset()
  const selectedSegment = getSelectedSegment()
  if (preset.scaleName === "none") {
    return preset.segments[selectedSegment].note < MAX_NOTE
  } else {
    return (
      getNextScaleNote(
        preset.segments[selectedSegment].note,
        preset.scaleName,
        preset.rootNote,
      ) < MAX_NOTE
    )
  }
}

export function canDecreaseSelectedSegmentNote() {
  const preset = getCurrentPreset()
  const selectedSegment = getSelectedSegment()
  if (preset.scaleName === "none") {
    return preset.segments[selectedSegment].note > MIN_NOTE
  } else {
    return (
      getPreviousScaleNote(
        preset.segments[selectedSegment].note,
        preset.scaleName,
        preset.rootNote,
      ) > MIN_NOTE
    )
  }
}

export function setSelectedSegmentNote(note: number) {
  if (note < MIN_NOTE || note > MAX_NOTE) {
    return
  }
  updateSelectedSegment(() => ({ note }))
}

export function setNoteLength(length: number) {
  if (length < MIN_NOTE_LENGTH || length > MAX_NOTE_LENGTH) {
    return
  }
  updateSelectedSegment(() => ({ noteLength: length }))
}

export function increaseSelectedSegmentCC() {
  updateSelectedSegment((s) => ({ cc: Math.min(MAX_CC, s.cc + 1) }))
}

export function decreaseSelectedSegmentCC() {
  updateSelectedSegment((s) => ({ cc: Math.max(MIN_CC, s.cc - 1) }))
}

export function setSelectedSegmentCC(cc: number) {
  if (cc < MIN_CC || cc > MAX_CC) {
    return
  }
  updateSelectedSegment(() => ({ cc }))
}

export function canIncreaseSelectedSegmentCC() {
  const segments = getCurrentPreset().segments
  return segments[getSelectedSegment()].cc < MAX_CC
}

export function canDecreaseSelectedSegmentCC() {
  const segments = getCurrentPreset().segments
  return segments[getSelectedSegment()].cc > MIN_CC
}

export function increaseSelectedSegmentChannel() {
  updateSelectedSegment((s) => ({ ch: Math.min(MAX_CHANNEL, s.ch + 1) }))
}

export function decreaseSelectedSegmentChannel() {
  updateSelectedSegment((s) => ({ ch: Math.max(MIN_CHANNEL, s.ch - 1) }))
}

export function setSelectedSegmentChannel(ch: number) {
  if (ch < MIN_CHANNEL || ch > MAX_CHANNEL) {
    return
  }
  updateSelectedSegment(() => ({ ch }))
}

export function canIncreaseSelectedSegmentChannel() {
  const segments = getCurrentPreset().segments
  return segments[getSelectedSegment()].ch < 16
}

export function canDecreaseSelectedSegmentChannel() {
  const segments = getCurrentPreset().segments
  return segments[getSelectedSegment()].ch > 1
}

export function updateSelectedSegmentColor(color: string) {
  updateSelectedSegment(() => ({ colorFront: color, colorBack: color }))
}

export function updateSelectedSegmentColorFront(color: string) {
  updateSelectedSegment((s) => ({
    colorFront: color,
    colorBack: s.colorLinked ? color : s.colorBack,
  }))
}

export function updateSelectedSegmentColorBack(color: string) {
  updateSelectedSegment(() => ({
    colorBack: color,
  }))
}

export function setAllSegmentsColor(color: string) {
  updateCurrentPreset((state) => {
    if (!state.preset) return state
    const segments = state.preset.segments.map((s) => ({
      ...s,
      colorFront: color,
      colorBack: color,
    }))
    return { preset: { ...state.preset, segments } }
  })
}

export function setAllSegmentsFrontColor(color: string) {
  updateCurrentPreset((state) => {
    if (!state.preset) return state
    const segments = state.preset.segments.map((s) => ({
      ...s,
      colorFront: color,
      colorBack: s.colorLinked ? color : s.colorBack,
    }))
    return { preset: { ...state.preset, segments } }
  })
}

export function setAllSegmentsBackColor(color: string) {
  updateCurrentPreset((state) => {
    if (!state.preset) return state
    const segments = state.preset.segments.map((s) => ({
      ...s,
      colorBack: s.colorLinked ? state.preset!.segments[0].colorFront : color,
    }))
    return { preset: { ...state.preset, segments } }
  })
}

export function setAllSegmentsColorFromSlider(color: string) {
  updateCurrentPreset((state) => {
    if (!state.preset) return state
    const segments = state.preset.segments.map((s) => ({
      ...s,
      colorFront: color,
      colorBack: s.colorLinked ? color : s.colorBack,
    }))
    return { preset: { ...state.preset, segments } }
  })
}

export function toggleColorLinking() {
  updateSelectedSegment((s) => {
    const newLinked = !s.colorLinked
    return {
      colorLinked: newLinked,
      colorBack: newLinked ? s.colorFront : s.colorBack,
    }
  })
}

export function canIncreaseSelectedSegmentWidth() {
  const segments = getCurrentPreset().segments
  return !segments.some((s, i) => i !== getSelectedSegment() && s.width <= 1)
}

export function canDecreaseSelectedSegmentWidth() {
  const segments = getCurrentPreset().segments
  const segmentCount = segments.length
  return segments[getSelectedSegment()].width - segmentCount >= 0
}

export function increaseSelectedSegmentWidth() {
  if (!canIncreaseSelectedSegmentWidth()) {
    return
  }

  updateCurrentPreset((state) => {
    const segments = state.preset!.segments.map((segment) => ({
      ...segment,
      scalingOperations: [...segment.scalingOperations],
    }))
    const segmentCount = segments.length
    const selectedIndex = getSelectedSegment()

    segments.forEach((segment, i) => {
      if (i === selectedIndex) {
        segment.width += segmentCount - 1
        segment.scalingOperations.push("increase")
      } else {
        segment.width -= 1
        segment.scalingOperations.push("passivelyDecrease")
      }
    })

    const segmentsCalculated = calculatePositionsWithoutStore(
      segments,
      state.preset!.spacing,
    )

    return {
      preset: {
        ...state.preset!,
        segments: segmentsCalculated,
        scalingOperations: [
          ...(state.preset?.scalingOperations || []),
          "passivelyDecrease",
        ],
      },
    }
  })
}

export function makeAllSegmentsEqualWidth() {
  updateCurrentPreset((state) => {
    const length = calculateSegmentWidth(
      state.preset!.segments.length,
      state.preset!.spacing,
    )
    const segments = state.preset!.segments.map((segment) => ({
      ...segment,
      width: length,
      scalingOperations: [],
    }))

    const segmentsCalculated = calculatePositionsWithoutStore(
      segments,
      state.preset!.spacing,
    )

    return {
      preset: { ...state.preset!, segments: segmentsCalculated, unsaved: true },
    }
  })
}

export function decreaseSelectedSegmentWidth() {
  if (!canDecreaseSelectedSegmentWidth()) {
    return
  }

  updateCurrentPreset((state) => {
    const segments = state.preset!.segments.map((segment) => ({ ...segment }))
    const segmentCount = segments.length
    const selectedIndex = getSelectedSegment()

    segments.forEach((segment, i) => {
      if (i === selectedIndex) {
        segment.scalingOperations = [
          ...(segment.scalingOperations || []),
          "decrease",
        ]
        segment.width -= segmentCount - 1
      } else {
        segment.scalingOperations = [
          ...(segment.scalingOperations || []),
          "passivelyIncrease",
        ]
        segment.width += 1
      }
    })

    const segmentsCalculated = calculatePositionsWithoutStore(
      segments,
      state.preset!.spacing,
    )

    return {
      preset: {
        ...state.preset!,
        segments: segmentsCalculated,
        scalingOperations: [
          ...(state.preset?.scalingOperations || []),
          "passivelyIncrease",
        ],
      },
    }
  })
}

export function canDeleteSegment() {
  const segments = getCurrentPreset().segments
  return segments.length > 1
}

export function useCanDeleteSegment() {
  return useCurrentPreset().segments.length > 1
}

export function useCanAddSegment() {
  return useCurrentPreset().segments.length < MAX_SEGMENTS
}

export function canAddSegment() {
  const currentPreset = getCurrentPreset()

  // Check max segments limit
  if (currentPreset.segments.length >= MAX_SEGMENTS) {
    return false
  }

  // Calculate new base width
  const numSegments = currentPreset.segments.length
  const spacing = currentPreset.spacing
  const baseWidth = calculateSegmentWidth(numSegments + 1, spacing)

  if (baseWidth <= 0) {
    return false
  }

  // Test if any segment would have invalid width
  const testSegments = currentPreset.segments.map((segment) => ({
    ...segment,
    scalingOperations: [...segment.scalingOperations],
  }))

  let wouldHaveInvalidWidth = false
  testSegments.forEach((s) => {
    s.width = baseWidth

    s.scalingOperations.forEach((op) => {
      switch (op) {
        case "increase":
          s.width += numSegments
          break
        case "decrease":
          s.width -= numSegments
          break
        case "passivelyIncrease":
          s.width += 1
          break
        case "passivelyDecrease":
          s.width -= 1
          break
      }
    })

    if (s.width <= 0) {
      wouldHaveInvalidWidth = true
    }
  })

  return !wouldHaveInvalidWidth
}

export function deleteSelectedSegment() {
  updateCurrentPreset((state) => {
    if (!canDeleteSegment()) {
      return state
    }

    const segments = [...state.preset!.segments]
    const deletedSegment = segments[getSelectedSegment()]

    const baseWidth = calculateSegmentWidth(
      segments.length - 1,
      state.preset!.spacing,
    )

    segments.splice(getSelectedSegment(), 1)

    const preset = state.preset!
    const newScalingOperations = [...(preset.scalingOperations || [])]

    deletedSegment.scalingOperations.forEach((op) => {
      switch (op) {
        case "increase":
          newScalingOperations.push("passivelyIncrease")
          break
        case "decrease":
          newScalingOperations.push("passivelyDecrease")
          break
      }
    })

    const reverseApplyScaling = segments.map((segment) => {
      const updatedSegment = {
        ...segment,
        scalingOperations: [...segment.scalingOperations],
      }

      deletedSegment.scalingOperations.forEach((op) => {
        switch (op) {
          case "increase":
            updatedSegment.scalingOperations.push("passivelyIncrease")
            break
          case "decrease":
            updatedSegment.scalingOperations.push("passivelyDecrease")
            break
        }
      })

      return updatedSegment
    })

    const updatedSegments = reverseApplyScaling.map((segment) => {
      let newWidth = baseWidth

      segment.scalingOperations.forEach((op) => {
        switch (op) {
          case "increase":
            newWidth += segments.length
            break
          case "decrease":
            newWidth -= segments.length
            break
          case "passivelyIncrease":
            newWidth += 1
            break
          case "passivelyDecrease":
            newWidth -= 1
            break
        }
      })

      return {
        ...segment,
        width: newWidth,
      }
    })

    const newSelectedSegment = Math.min(
      getSelectedSegment(),
      segments.length - 1,
    )

    setSelectedSegment(newSelectedSegment)

    const segmentsCalculated = calculatePositionsWithoutStore(
      updatedSegments,
      state.preset!.spacing,
    )

    return {
      preset: {
        ...state.preset!,
        segments: segmentsCalculated,
        scalingOperations: newScalingOperations,
      },
      selectedSegment: newSelectedSegment,
    }
  })
}

export function setSpacing(spacing: number) {
  updateCurrentPreset((state) => {
    const width = calculateSegmentWidth(state.preset!.segments.length, spacing)
    if (width <= 0) {
      return state
    }

    const updatedSegments = state.preset!.segments.map((segment) => ({
      ...segment,
      width: width,
    }))

    const segmentsCalculated = calculatePositionsWithoutStore(
      updatedSegments,
      spacing,
    )
    return {
      preset: { ...state.preset!, segments: segmentsCalculated, spacing },
    }
  })
}

export function setBrightness(brightness: number) {
  updateCurrentPreset((state) => ({
    preset: { ...state.preset!, brightness },
  }))
}

export function setFrontOff(frontOff: boolean) {
  updateCurrentPreset((state) => ({
    preset: { ...state.preset!, frontOff },
  }))
}

export function setRootNote(rootNote: number) {
  updateCurrentPreset((state) => ({
    preset: {
      ...state.preset!,
      rootNote,
      segments: state.preset!.segments.map((segment) => ({
        ...segment,
        note:
          state.preset!.scaleName === "none"
            ? segment.note
            : quantizeNote(
                segment.note,
                state.preset!.scaleName as ScaleName,
                rootNote,
              ),
      })),
    },
  }))
}
export function setSendNote(sendNote: boolean) {
  updateCurrentPreset((state) => ({
    preset: { ...state.preset!, sendNote },
  }))
}

export function setSendCC(sendCC: boolean) {
  updateCurrentPreset((state) => ({
    preset: { ...state.preset!, sendCC },
  }))
}

export function setAllsendCC(sendCC: boolean) {
  updateSelectedSegment(() => ({
    sendCC,
  }))
  updateCurrentPreset((state) => {
    const segments = state.preset!.segments.map((s) => ({
      ...s,
      sendCC,
    }))
    return { preset: { ...state.preset!, segments } }
  })
}

export function setChokeActive(chokeActive: boolean) {
  updateCurrentPreset((state) => ({
    preset: { ...state.preset!, chokeActive },
  }))
}

export function setSendChokePb(sendChokePB: boolean) {
  updateCurrentPreset((state) => ({
    preset: { ...state.preset!, sendChokePB },
  }))
}

export function setSendChokeCC(sendChokeCC: boolean) {
  updateCurrentPreset((state) => ({
    preset: { ...state.preset!, sendChokeCC },
  }))
}

export function setSendChokeNote(sendChokeNote: boolean) {
  updateCurrentPreset((state) => ({
    preset: { ...state.preset!, sendChokeNote },
  }))
}

export function setMinVelocity(minVelocity: number) {
  updateSelectedSegment(() => ({ velocityMin: minVelocity }))
}

export function setMaxVelocity(maxVelocity: number) {
  updateSelectedSegment(() => ({ velocityMax: maxVelocity }))
}

export function setVelocityRange(velocityRange: [number, number]) {
  updateSelectedSegment(() => ({
    velocityMin: velocityRange[0],
    velocityMax: velocityRange[1],
  }))
}

export function setVelocityCurve(velocityCurve: CurveType) {
  updateSelectedSegment(() => ({ velocityCurve }))
}

export function markCurrentPresetSaved() {
  updateCurrentPreset(
    (state) => ({
      preset: { ...state.preset!, unsaved: false, transpose: 0 },
    }),
    false,
  )
}

export function setCCMin(ccMin: number) {
  updateSelectedSegment(() => ({ ccMin }))
}

export function setCCMax(ccMax: number) {
  updateSelectedSegment(() => ({ ccMax }))
}

export function setCCRange(ccRange: [number, number]) {
  updateSelectedSegment(() => ({ ccMin: ccRange[0], ccMax: ccRange[1] }))
}

export function setCCCurve(ccCurve: CurveType) {
  updateSelectedSegment(() => ({ ccCurve }))
}

// Animation

export function setAnimationType(animationType: AnimationType) {
  updateCurrentPreset((state) => ({
    preset: { ...state.preset!, animationType },
  }))
}

//Choke

export function setChokeCC(chokeCC: number) {
  updateCurrentPreset((state) => ({
    preset: { ...state.preset!, chokeCC },
  }))
}

export function incrementChokeCC() {
  updateCurrentPreset((state) => ({
    preset: {
      ...state.preset!,
      chokeCC: Math.min(CHOKE_CC_MAX, state.preset!.chokeCC + 1),
    },
  }))
}

export function decrementChokeCC() {
  updateCurrentPreset((state) => ({
    preset: {
      ...state.preset!,
      chokeCC: Math.max(CHOKE_CC_MIN, state.preset!.chokeCC - 1),
    },
  }))
}

export function incrementChokeCH() {
  updateCurrentPreset((state) => ({
    preset: {
      ...state.preset!,
      chokeCh: Math.min(MAX_CHANNEL, state.preset!.chokeCh + 1),
    },
  }))
}

export function decrementChokeCH() {
  updateCurrentPreset((state) => ({
    preset: {
      ...state.preset!,
      chokeCh: Math.max(MIN_CHANNEL, state.preset!.chokeCh - 1),
    },
  }))
}

export function setChokeNote(chokeNote: number) {
  updateCurrentPreset((state) => ({
    preset: { ...state.preset!, chokeNote },
  }))
}

export function incrementChokeNote() {
  updateCurrentPreset((state) => ({
    preset: {
      ...state.preset!,
      chokeNote: Math.min(CHOKE_NOTE_MAX, state.preset!.chokeNote + 1),
    },
  }))
}

export function decrementChokeNote() {
  updateCurrentPreset((state) => ({
    preset: {
      ...state.preset!,
      chokeNote: Math.max(CHOKE_NOTE_MIN, state.preset!.chokeNote - 1),
    },
  }))
}

export function setChokeColor(chokeColor: string) {
  updateCurrentPreset((state) => ({
    preset: { ...state.preset!, chokeColor },
  }))
}

export function useAllColorsInPreset() {
  const preset = useCurrentPreset()
  const colors = new Set<string>()
  for (const segment of preset!.segments) {
    colors.add(segment.colorFront)
    colors.add(segment.colorBack)
  }
  return Array.from(colors)
}
//trigger Input

export function setTrigActive(sendTrig: boolean) {
  updateCurrentPreset((state) => ({
    preset: { ...state.preset!, sendTrig },
  }))
}

export function setTrigNote(trigNote: number) {
  updateCurrentPreset((state) => ({
    preset: { ...state.preset!, trigNote },
  }))
}

export function incrementTrigNote() {
  updateCurrentPreset((state) => ({
    preset: {
      ...state.preset!,
      trigNote: Math.min(MAX_NOTE, state.preset!.trigNote + 1),
    },
  }))
}

export function decrementTrigNote() {
  updateCurrentPreset((state) => ({
    preset: {
      ...state.preset!,
      trigNote: Math.max(MIN_NOTE, state.preset!.trigNote - 1),
    },
  }))
}

export function setTrigCh(trigCh: number) {
  updateCurrentPreset((state) => ({
    preset: { ...state.preset!, trigCh },
  }))
}
export function incrementTrigCh() {
  updateCurrentPreset((state) => ({
    preset: {
      ...state.preset!,
      trigCh: Math.min(MAX_CHANNEL, state.preset!.trigCh + 1),
    },
  }))
}

export function decrementTrigCh() {
  updateCurrentPreset((state) => ({
    preset: {
      ...state.preset!,
      trigCh: Math.max(MIN_CHANNEL, state.preset!.trigCh - 1),
    },
  }))
}

export function setScaleName(scaleName: ExtendedScaleName) {
  updateCurrentPreset((state) => ({
    preset: {
      ...state.preset!,
      scaleName,
      segments: state.preset!.segments.map((segment) => ({
        ...segment,
        note:
          scaleName === "none"
            ? segment.note
            : quantizeNote(
                segment.note,
                scaleName as ScaleName,
                state.preset!.rootNote,
              ),
      })),
    },
  }))
}

export function transposeAllSegments(transposition: number) {
  updateCurrentPreset((state) => {
    const segments = state.preset!.segments.map((segment) => ({
      ...segment,
      note: Math.max(
        MIN_NOTE,
        Math.min(MAX_NOTE, segment.note + transposition),
      ),
    }))
    return {
      preset: {
        ...state.preset!,
        segments,
        transpose: (state.preset!.transpose ?? 0) + transposition, // <-- update transpose here
      },
    }
  })
}

//save state

export function useIsPresetUnsaved() {
  return useCurrentPreset().unsaved
}
