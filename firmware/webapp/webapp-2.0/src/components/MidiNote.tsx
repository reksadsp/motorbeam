import { midiToNote } from "@/helpers/music.helpers"

export function MidiNote({ midiNumber }: { midiNumber: number }) {
  const note = midiToNote(midiNumber)

  return (
    <div
      key={midiNumber}
      className="relative flex w-full items-center justify-center"
    >
      <div className="relative">
        <span className="block text-center">{note}</span>
        <span className="absolute -right-6 top-0 text-xs text-muted-foreground">
          {midiNumber}
        </span>
      </div>
    </div>
  )
}
