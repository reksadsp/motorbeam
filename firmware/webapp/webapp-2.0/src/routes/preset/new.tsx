import { ColorPicker } from "@/components/color-picker/color-picker"
import { Button } from "@/components/ui/button"

import { createPreset } from "@/stores/preset.store"

import ElasticSlider from "@/components/ElasticSlider"
import { PickSpacing } from "@/components/pickSpacing"
import { SettingsLabel } from "@/components/settings-label"
import { Toggle } from "@/components/Toggle"
import { LabeledValueStepper } from "@/components/value-stepper"
import { NoteSettings } from "@/routes/preset/__presetLayout/segments"
import { createFileRoute } from "@tanstack/react-router"
import { useEffect, useState } from "react"
import {
  MAX_CHANNEL,
  MAX_NOTE,
  MAX_SEGMENTS,
  MIN_CHANNEL,
  MIN_NOTE,
  MIN_SEGMENTS,
} from "../../../constants"
import { MidiNote } from "@/components/MidiNote"
export const Route = createFileRoute("/preset/new")({
  component: () => <Page />,
})

function PageSection({
  title,
  children,
}: {
  title: string
  children: React.ReactNode
}) {
  return (
    <div className="flex flex-col gap-6 px-1 pt-5">
      <SettingsLabel label={title} className="text-sm font-light" />
      {children}
    </div>
  )
}

function Page() {
  const navigate = Route.useNavigate()
  const [spacing, setSpacing] = useState(2)
  const [color, setColor] = useState("#FF00FF")
  const [numSegments, setNumSegments] = useState(5)
  const [constantNote, SetConstantNote] = useState(false)
  const [constantChannel, setConstantChannel] = useState(false)
  const [startNote, setStartNote] = useState(MIN_NOTE)
  const [startChannel, setStartChannel] = useState(MIN_CHANNEL)

  //create on change
  useEffect(() => {
    createPreset({
      numSegments: numSegments,
      spacing: spacing,
      color: color,
      startNote: startNote,
      startChannel: startChannel,
      constantNote: constantNote,
      constantChannel: constantChannel,
    })
  }, [
    numSegments,
    spacing,
    color,
    constantNote,
    constantChannel,
    startNote,
    startChannel,
  ])

  //create on first render
  useEffect(() => {
    createPreset({
      startNote: MIN_NOTE,
      startChannel: MIN_CHANNEL,
      constantNote: false,
      constantChannel: false,
      numSegments: numSegments,
      spacing: spacing,
      color: color,
    })
  }, [])

  return (
    <div className="relative flex h-full max-h-full flex-col justify-between">
      <div className="w-full text-xl font-light text-muted-foreground">
        CREATE PRESET
      </div>
      <div className="relative flex flex-col justify-center gap-5 divide-y divide-border overflow-y-scroll px-2 pb-16">
        <PageSection title="Segments">
          <ElasticSlider
            min={MIN_SEGMENTS}
            max={MAX_SEGMENTS}
            mode="single"
            value={numSegments}
            onChange={(value) => setNumSegments(value)}
          />
        </PageSection>

        <PageSection title="Color">
          <ColorPicker color={color} onChange={setColor} />
        </PageSection>

        <PageSection title="Spacing">
          <PickSpacing value={spacing} onChange={setSpacing} />
        </PageSection>

        <PageSection title="CC & Note Generation">
          <div className="mx flex flex-row justify-between">
            <Toggle
              checked={constantNote}
              title="Constant Note"
              onCheckedChange={() => SetConstantNote(!constantNote)}
              className="flex-1"
            />

            <Toggle
              checked={constantChannel}
              title="Constant Channel"
              onCheckedChange={() => setConstantChannel(!constantChannel)}
              className="flex-1"
            />
          </div>

          <div className="flex flex-col">
            <LabeledValueStepper
              label="START NOTE"
              value={<MidiNote midiNumber={startNote} />}
              increment={() => setStartNote(startNote + 1)}
              decrement={() => setStartNote(startNote - 1)}
              incrementDisabled={startNote >= MAX_NOTE}
              decrementDisabled={startNote <= MIN_NOTE}
            >
              <NoteSettings note={startNote} setNote={setStartNote} />
            </LabeledValueStepper>

            <LabeledValueStepper
              label="START CH"
              value={startChannel}
              increment={() => setStartChannel(startChannel + 1)}
              decrement={() => setStartChannel(startChannel - 1)}
              incrementDisabled={startChannel >= MAX_CHANNEL}
              decrementDisabled={startChannel <= MIN_CHANNEL}
              className="flex-1"
            />
          </div>
        </PageSection>
      </div>

      <Button
        variant="secondary"
        className="fixed -left-0 bottom-0 h-12 w-screen rounded-lg text-lg font-light uppercase text-muted-foreground"
        onClick={() => {
          navigate({ to: "/preset", resetScroll: true })
        }}
      >
        Initialize Preset
      </Button>
    </div>
  )
}
