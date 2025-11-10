import { ColorPicker } from "@/components/color-picker/color-picker"
import ElasticSlider from "@/components/ElasticSlider"
import { NoteGrid } from "@/components/note-grid"
import { Selection } from "@/components/select"
import { SettingsLabel } from "@/components/settings-label"
import { Button } from "@/components/ui/button"
import { Input } from "@/components/ui/input"
import { LabeledValueStepper } from "@/components/value-stepper"
import { formatMIDI, isValidNote, noteToMIDI } from "@/helpers/music.helpers"
import { CurveType, Segment } from "@/models/segment.model"
import { AnimationType } from "@/models/preset.model"
import { progChangeCh } from "@/models/settings.model"
import {
  addSegment,
  canDecreaseSelectedSegmentCC,
  canDecreaseSelectedSegmentChannel,
  canDecreaseSelectedSegmentNote,
  canDecreaseSelectedSegmentWidth,
  canIncreaseSelectedSegmentCC,
  canIncreaseSelectedSegmentChannel,
  canIncreaseSelectedSegmentNote,
  canIncreaseSelectedSegmentWidth,
  decreaseSelectedSegmentCC,
  decreaseSelectedSegmentChannel,
  decreaseSelectedSegmentNote,
  decreaseSelectedSegmentWidth,
  deleteSelectedSegment,
  increaseSelectedSegmentCC,
  increaseSelectedSegmentChannel,
  increaseSelectedSegmentNote,
  increaseSelectedSegmentWidth,
  makeAllSegmentsEqualWidth,
  setAllSegmentsColor,
  setCCCurve,
  setCCRange,
  setSelectedSegmentCC,
  setSelectedSegmentChannel,
  setSelectedSegmentNote,
  setVelocityCurve,
  setVelocityRange,
  setNoteLength,
  toggleColorLinking,
  updateSelectedSegmentColorBack,
  updateSelectedSegmentColorFront,
  useAllColorsInPreset,
  useCanAddSegment,
  useCanDeleteSegment,
  useCurrentSegment,
} from "@/stores/preset.store"
import { createFileRoute, useRouter } from "@tanstack/react-router"
import { ArrowLeft, Plus, Trash } from "lucide-react"
import {
  MAX_CC,
  MAX_CHANNEL,
  MAX_NOTE_LENGTH,
  MAX_VELOCITY,
  MIN_CC,
  MIN_CHANNEL,
  MIN_NOTE_LENGTH,
  MIN_VELOCITY,
} from "../../../../constants"
import { MidiNote } from "@/components/MidiNote"

export const Route = createFileRoute("/preset/__presetLayout/segments")({
  component: SegmentsPage,
})

function SegmentsPage() {
  return (
    <div className="flex flex-col items-center gap-4 pt-4">
      <SegmentActionBar />
      <SegmentSettings />
    </div>
  )
}

function SegmentActionBar() {
  const canDeleteSegment = useCanDeleteSegment()
  const canAddSegment = useCanAddSegment()
  const router = useRouter()

  return (
    <div className="flex w-full justify-between">
      <Button className="h-10 w-12" onClick={() => router.history.back()}>
        <ArrowLeft />
      </Button>

      <div className="flex gap-2">
        <Button
          onClick={addSegment}
          disabled={!canAddSegment}
          className="h-10 w-12"
        >
          <Plus />
        </Button>
        <Button
          onClick={deleteSelectedSegment}
          disabled={!canDeleteSegment}
          className="h-10 w-12"
        >
          <Trash />
        </Button>
      </div>
    </div>
  )
}

interface SegmentComponentProps {
  segment: Segment
}

interface NoteSettingsProps {
  note: number
  setNote: (note: number) => void
}

export function NoteSettings({ note, setNote }: NoteSettingsProps) {
  const handleNoteInput = (e: React.ChangeEvent<HTMLInputElement>) => {
    const value = e.target.value.toUpperCase()
    if (isValidNote(value)) {
      try {
        const midiValue = noteToMIDI(value)
        setSelectedSegmentNote(midiValue)
      } catch {
        // Invalid note format, ignore
      }
    }
  }

  return (
    <div className="flex w-full flex-col gap-8">
      <div className="flex flex-col gap-4">
        <div className="flex items-center gap-2">
          <Input
            className="w-24"
            placeholder="C4"
            defaultValue={formatMIDI(note)}
            onChange={handleNoteInput}
          />
          <span className="text-sm text-muted-foreground">(e.g. C4, F#3)</span>
        </div>
        <div className="flex flex-row gap-2">
          <Button className="h-12 w-full" onClick={() => setNote(note - 12)}>
            -1 Octave
          </Button>
          <Button className="h-12 w-full" onClick={() => setNote(note + 12)}>
            +1 Octave
          </Button>
        </div>
      </div>
      <NoteGrid selectedNote={note} onNoteSelect={setNote} />
    </div>
  )
}

function CCSettings({ segment }: SegmentComponentProps) {
  return (
    <div className="flex w-full flex-col gap-2">
      <div className="mb-4 flex w-full flex-col gap-2">
        <Input
          placeholder="Set cc value"
          type="number"
          min={MIN_CC}
          max={MAX_CC}
          className="h-10 w-full rounded-lg"
          defaultValue={segment.cc}
          onBlur={(e) => setSelectedSegmentCC(Number(e.target.value))}
          onKeyDown={(e) => {
            if (e.key === "Enter") {
              e.currentTarget.blur()
            }
          }}
          onChange={(e) => setSelectedSegmentCC(Number(e.target.value))}
        />
      </div>
      <div className="flex flex-row gap-2">
        <Button
          className="h-10 w-full"
          onClick={() => setSelectedSegmentCC(MIN_CC)}
        >
          MIN
        </Button>
        <Button
          className="h-10 w-full"
          onClick={() => setSelectedSegmentCC(MAX_CC)}
        >
          MAX
        </Button>
      </div>
    </div>
  )
}

function ChannelSettings({ segment }: SegmentComponentProps) {
  return (
    <div className="flex w-full flex-col gap-2">
      <div className="mb-4 flex w-full flex-col gap-2">
        <Input
          placeholder="Set channel"
          type="number"
          min={MIN_CHANNEL}
          max={MAX_CHANNEL}
          className="h-10 w-full rounded-lg"
          defaultValue={segment.ch}
          onBlur={(e) => setSelectedSegmentChannel(Number(e.target.value))}
          onKeyDown={(e) => {
            if (e.key === "Enter") {
              e.currentTarget.blur()
            }
          }}
          onChange={(e) => setSelectedSegmentChannel(Number(e.target.value))}
        />
      </div>
      <div className="flex flex-row gap-2">
        <Button
          className="h-10 w-full"
          onClick={() => setSelectedSegmentChannel(MIN_CHANNEL)}
        >
          MIN
        </Button>
        <Button
          className="h-10 w-full"
          onClick={() => setSelectedSegmentChannel(MAX_CHANNEL)}
        >
          MAX
        </Button>
      </div>
    </div>
  )
}

interface ColorSectionProps {
  segment: Segment
  colors: string[]
}

function ColorSection({ segment, colors }: ColorSectionProps) {
  return (
    <section className="flex w-full flex-col gap-8">
      <SettingsLabel label="COLORS">
        <div className="flex flex-row items-center gap-2 overflow-y-scroll">
          <div className="text-sm text-muted-foreground">
            Colors from this preset
          </div>
        </div>
        <div className="flex flex-col gap-4">
          <ColorOptions
            label="Front Color"
            colors={colors}
            onClick={updateSelectedSegmentColorFront}
          />
          <ColorOptions
            label="Back Color"
            colors={colors}
            onClick={updateSelectedSegmentColorBack}
            disabled={segment.colorLinked}
          />
          <div className="flex flex-col gap-2">
            <div className="text-sm text-muted-foreground">All segments</div>
            <div className="flex flex-row flex-wrap gap-2">
              {colors.map((color) => (
                <Button
                  key={`all-${color}`}
                  className="!h-6 !w-6 min-w-0 rounded-full p-0"
                  style={{ backgroundColor: color }}
                  onClick={() => setAllSegmentsColor(color)}
                />
              ))}
            </div>
            <div className="flex flex-col gap-4">
              <ColorPicker
                color={segment.colorFront}
                onChange={(color: string) => setAllSegmentsColor(color)}
              />
            </div>
          </div>
        </div>
      </SettingsLabel>
      <ColorPicker
        color={segment.colorFront}
        onChange={(color: string) => updateSelectedSegmentColorFront(color)}
      />
      <div className="flex items-center gap-2">
        <Button className="h-10 w-full" onClick={toggleColorLinking}>
          {segment.colorLinked ? "Unlink" : "Link front and back colors"}
        </Button>
      </div>
      <ColorPicker
        color={segment.colorBack}
        onChange={(color: string) => updateSelectedSegmentColorBack(color)}
        disabled={segment.colorLinked}
      />
    </section>
  )
}

interface ColorOptionsProps {
  label: string
  colors: string[]
  onClick: (color: string) => void
  disabled?: boolean
}

function ColorOptions({
  label,
  colors,
  onClick,
  disabled = false,
}: ColorOptionsProps) {
  return (
    <div>
      <div className="mb-2 text-sm text-muted-foreground">{label}</div>
      <div className="flex flex-row flex-wrap gap-2">
        {colors.map((color) => (
          <Button
            key={`${label}-${color}`}
            className="!h-6 !w-6 min-w-0 rounded-full p-0"
            style={{ backgroundColor: color }}
            onClick={() => onClick(color)}
            disabled={disabled}
          />
        ))}
      </div>
    </div>
  )
}

interface CurveSelectorProps {
  label: string
  value: CurveType
  onChange: (curve: CurveType) => void
}

function CurveSelector({ label, value, onChange }: CurveSelectorProps) {
  return (
    <div className="w-full space-y-4">
      <SettingsLabel label={label} />
      <Selection
        value={CurveType[value]}
        options={Object.keys(CurveType).filter((v) => isNaN(Number(v)))}
        onChange={(value) => {
          onChange(CurveType[value as keyof typeof CurveType])
        }}
      />
    </div>
  )
}

interface AnimationSelectorProps {
  label: string
  value: AnimationType
  onChange: (animationType: AnimationType) => void
}

export function AnimationSelector({
  label,
  value,
  onChange,
}: AnimationSelectorProps) {
  return (
    <div className="w-full space-y-4">
      <SettingsLabel label={label} />
      <Selection
        value={AnimationType[value]}
        options={Object.keys(AnimationType).filter((v) => isNaN(Number(v)))}
        onChange={(value) => {
          onChange(AnimationType[value as keyof typeof AnimationType])
        }}
      />
    </div>
  )
}

interface ProgChangeSelectorProps {
  label: string
  value: progChangeCh
  onChange: (progChangeCh: progChangeCh) => void
}

export function ProgChangeSelector({
  label,
  value,
  onChange,
}: ProgChangeSelectorProps) {
  return (
    <div className="w-full space-y-4">
      <SettingsLabel label={label} />
      <Selection
        value={progChangeCh[value]}
        options={Object.keys(progChangeCh).filter((v) => isNaN(Number(v)))}
        onChange={(value) => {
          onChange(progChangeCh[value as keyof typeof progChangeCh])
        }}
      />
    </div>
  )
}

function SegmentSettings() {
  const segment = useCurrentSegment()
  const colors = useAllColorsInPreset()

  if (!segment) return null

  return (
    <div className="flex w-full flex-col items-center gap-2 space-y-4 pb-4">
      <section className="flex w-full flex-col items-center gap-2 divide-y divide-primary/15">
        <LabeledValueStepper
          label="Note"
          value={<MidiNote midiNumber={segment.note} />}
          increment={increaseSelectedSegmentNote}
          decrement={decreaseSelectedSegmentNote}
          incrementDisabled={!canIncreaseSelectedSegmentNote()}
          decrementDisabled={!canDecreaseSelectedSegmentNote()}
        >
          <NoteSettings note={segment.note} setNote={setSelectedSegmentNote} />
        </LabeledValueStepper>

        <section className="w-full flex-col items-center space-y-4">
          <ElasticSlider
            title="Note Length"
            min={MIN_NOTE_LENGTH}
            max={MAX_NOTE_LENGTH}
            step={1}
            value={segment.noteLength}
            onChange={setNoteLength}
            mode="single"
          />
        </section>

        <LabeledValueStepper
          label="CC"
          value={segment.cc}
          increment={increaseSelectedSegmentCC}
          decrement={decreaseSelectedSegmentCC}
          incrementDisabled={!canIncreaseSelectedSegmentCC()}
          decrementDisabled={!canDecreaseSelectedSegmentCC()}
        >
          <CCSettings segment={segment} />
        </LabeledValueStepper>

        <LabeledValueStepper
          label="Channel"
          value={segment.ch}
          increment={increaseSelectedSegmentChannel}
          decrement={decreaseSelectedSegmentChannel}
          incrementDisabled={!canIncreaseSelectedSegmentChannel()}
          decrementDisabled={!canDecreaseSelectedSegmentChannel()}
        >
          <ChannelSettings segment={segment} />
        </LabeledValueStepper>

        <LabeledValueStepper
          label="Width"
          value={segment.width}
          increment={increaseSelectedSegmentWidth}
          decrement={decreaseSelectedSegmentWidth}
          incrementDisabled={!canIncreaseSelectedSegmentWidth()}
          decrementDisabled={!canDecreaseSelectedSegmentWidth()}
        >
          <Button className="h-10 w-full" onClick={makeAllSegmentsEqualWidth}>
            Make all segments equal width
          </Button>
        </LabeledValueStepper>
      </section>

      <section className="w-full space-y-14">
        <ColorSection segment={segment} colors={colors} />

        <section className="w-full space-y-4">
          <ElasticSlider
            title="Velocity Range"
            min={MIN_VELOCITY}
            max={MAX_VELOCITY}
            step={1}
            value={[segment.velocityMin, segment.velocityMax]}
            onChange={setVelocityRange}
            mode="range"
          />
          <CurveSelector
            label="Velocity Curve"
            value={segment.velocityCurve}
            onChange={setVelocityCurve}
          />
        </section>

        <section className="w-full space-y-4">
          <ElasticSlider
            title="CC Range"
            min={MIN_CC}
            max={MAX_CC}
            step={1}
            value={[segment.ccMin, segment.ccMax]}
            onChange={setCCRange}
            mode="range"
          />
          <CurveSelector
            label="CC Curve"
            value={segment.ccCurve}
            onChange={setCCCurve}
          />
        </section>
      </section>
    </div>
  )
}
