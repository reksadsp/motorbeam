import { ColorPicker } from "@/components/color-picker/color-picker"
// import ElasticSlider from "@/components/ElasticSlider"
import { MidiNote } from "@/components/MidiNote"
import { PickSpacing } from "@/components/pickSpacing"
import { Selection } from "@/components/select"
// import { SettingsLabel } from "@/components/settings-label"
import { Toggle } from "@/components/Toggle"
import {
  LabeledValueStepper,
  LabeledValueStepperOctaver,
} from "@/components/value-stepper"
import { setSelectedSegment } from "@/stores/appState.store"

import {
  decrementChokeCC,
  decrementChokeCH,
  decrementChokeNote,
  decrementTrigCh,
  decrementTrigNote,
  incrementChokeCC,
  incrementChokeCH,
  incrementChokeNote,
  incrementTrigCh,
  incrementTrigNote,
  setChokeActive,
  setChokeColor,
  setScaleName,
  setSendChokeCC,
  setSendChokeNote,
  setSpacing,
  setTrigActive,
  useCurrentPreset,
  setAnimationType,
  transposeAllSegments,
  setSendChokePb,
  setAllsendCC,
} from "@/stores/preset.store"
import { setSendNote, useCurrentSettings } from "@/stores/settings.store"
import { createFileRoute } from "@tanstack/react-router"
import { useEffect } from "react"
import {
  CHOKE_CC_MAX,
  CHOKE_CC_MIN,
  CHOKE_NOTE_MAX,
  CHOKE_NOTE_MIN,
  MAX_CHANNEL,
  MAX_NOTE,
  MIN_CHANNEL,
  MIN_NOTE,
} from "../../../../constants"
import { SettingsLabel } from "@/components/settings-label"
import { SCALE_NAMES, ScaleName } from "@/helpers/scale.helpers"
import { AnimationSelector } from "@/routes/preset/__presetLayout/segments"
export const Route = createFileRoute("/preset/__presetLayout/")({
  component: Page,
})

function Page() {
  const settings = useCurrentSettings()
  const preset = useCurrentPreset()

  useEffect(() => {
    setSelectedSegment(-1)
  }, [preset])

  if (!preset) return null
  if (!settings) return null

  return (
    <div className="mb-8 flex w-full flex-col gap-12">
      <section className="w-full space-y-4">
        <h2 className="text-lg font-semibold">Appearance</h2>

        <PickSpacing
          label="Pad Spacing"
          value={preset.spacing}
          onChange={setSpacing}
        />

        <AnimationSelector
          label="Animation Type"
          value={preset.animationType}
          onChange={setAnimationType}
        />
      </section>

      <section className="space-y-4">
        <h2 className="text-lg font-semibold">Musical Settings</h2>

        <div className="space-y-2">
          <SettingsLabel label="Scale" />
          <Selection
            value={preset.scaleName}
            options={["none", ...SCALE_NAMES]}
            //TODO: fix type
            onChange={(value) => setScaleName(value as ScaleName)}
          />
        </div>

        {/* {preset.scaleName !== "none" && (
          <LabeledValueStepper
            label="Root Note"
            value={<MidiNote midiNumber={preset.rootNote} />}
            increment={() => setRootNote(Math.min(127, preset.rootNote + 1))}
            decrement={() => setRootNote(Math.max(0, preset.rootNote - 1))}
            decrementDisabled={preset.rootNote <= 0}
            incrementDisabled={preset.rootNote >= 127}
          />
        )} */}

        <div className="flex items-center justify-between">
          <LabeledValueStepperOctaver
            label="Transpose"
            value={preset.transpose}
            increment={() => transposeAllSegments(1)}
            decrement={() => transposeAllSegments(-1)}
            octaveup={() => transposeAllSegments(12)}
            octavedown={() => transposeAllSegments(-12)}
            decrementDisabled={preset.transpose <= -36}
            incrementDisabled={preset.transpose >= 36}
          />
        </div>
      </section>

      <section className="space-y-8">
        <h2 className="text-lgfont-semibold">MIDI Sends</h2>

        <Toggle
          checked={settings.sendNote}
          title="Send Note"
          onCheckedChange={(checked) => setSendNote(checked)}
        />

        <Toggle
          checked={preset.segments[0].sendCC}
          title="Send CC"
          onCheckedChange={(checked) => setAllsendCC(checked)}
        />
      </section>

      <section className="space-y-4">
        <h2 className="text-lg font-semibold">Squeeze Settings</h2>

        <Toggle
          checked={preset.chokeActive}
          title="Squeeze Active"
          onCheckedChange={(checked) => setChokeActive(checked)}
        />

        {preset.chokeActive ? (
          <>
            <LabeledValueStepper
              label="Squeeze Ch"
              value={preset.chokeCh}
              increment={() => incrementChokeCH()}
              decrement={() => decrementChokeCH()}
              decrementDisabled={preset.chokeCh <= MIN_CHANNEL}
              incrementDisabled={preset.chokeCh >= MAX_CHANNEL}
            />
            <Toggle
              checked={preset.sendChokePB}
              title="Send Squeeze Pitchbend"
              onCheckedChange={(checked) => setSendChokePb(checked)}
            />

            <Toggle
              checked={preset.sendChokeCC}
              title="Send Squeeze CC"
              onCheckedChange={(checked) => setSendChokeCC(checked)}
            />

            {preset.sendChokeCC ? (
              <LabeledValueStepper
                label="Squeeze CC"
                value={preset.chokeCC}
                increment={() => incrementChokeCC()}
                decrement={() => decrementChokeCC()}
                decrementDisabled={preset.chokeCC <= CHOKE_CC_MIN}
                incrementDisabled={preset.chokeCC >= CHOKE_CC_MAX}
              />
            ) : null}

            <Toggle
              checked={preset.sendChokeNote}
              title="Send Squeeze Note"
              onCheckedChange={(checked) => setSendChokeNote(checked)}
            />
            {preset.sendChokeNote ? (
              <div className="flex items-center justify-between">
                <LabeledValueStepper
                  label="Squeeze Note"
                  value={<MidiNote midiNumber={preset.chokeNote} />}
                  increment={() => incrementChokeNote()}
                  decrement={() => decrementChokeNote()}
                  decrementDisabled={preset.chokeNote <= CHOKE_NOTE_MIN}
                  incrementDisabled={preset.chokeNote >= CHOKE_NOTE_MAX}
                />
              </div>
            ) : null}

            <div className="flex items-center justify-between">
              <ColorPicker color={preset.chokeColor} onChange={setChokeColor} />
            </div>
          </>
        ) : null}
      </section>

      <section className="space-y-4">
        <h2 className="text-lg font-semibold">Trigger Input</h2>

        <Toggle
          checked={preset.sendTrig}
          title="Trigger Input active"
          onCheckedChange={(checked) => setTrigActive(checked)}
        />

        {preset.sendTrig ? (
          <LabeledValueStepper
            label="Trigger Input Midi Note"
            value={<MidiNote midiNumber={preset.trigNote} />}
            increment={() => incrementTrigNote()}
            decrement={() => decrementTrigNote()}
            decrementDisabled={preset.trigNote <= MIN_NOTE}
            incrementDisabled={preset.trigNote >= MAX_NOTE}
          />
        ) : null}

        {preset.sendTrig ? (
          <LabeledValueStepper
            label="Trigger Input Midi Channel"
            value={preset.trigCh}
            increment={() => incrementTrigCh()}
            decrement={() => decrementTrigCh()}
            decrementDisabled={preset.trigCh <= MIN_CHANNEL}
            incrementDisabled={preset.trigCh >= MAX_CHANNEL}
          />
        ) : null}
      </section>
    </div>
  )
}
