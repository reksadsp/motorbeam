import { MidiNote } from "@/components/MidiNote"
import { ScrollArea } from "@/components/ui/scroll-area"
import { useEffect, useRef } from "react"
import { MAX_NOTE, MIN_NOTE } from "../../constants"

interface NoteGridProps {
  selectedNote: number | null
  onNoteSelect: (note: number) => void
}

export function NoteGrid({ selectedNote, onNoteSelect }: NoteGridProps) {
  const noteRefs = useRef<(HTMLDivElement | null)[]>([])
  const prevSelectedNote = useRef<number | null>(null)
  const scrollAreaRef = useRef<HTMLDivElement>(null)
  const isClickSelection = useRef(false)

  const notes = Array.from(
    { length: MAX_NOTE - MIN_NOTE + 1 },
    (_, i) => MIN_NOTE + i,
  )

  useEffect(() => {
    if (
      selectedNote !== null &&
      selectedNote !== prevSelectedNote.current &&
      !isClickSelection.current
    ) {
      const noteElement = noteRefs.current[selectedNote]
      const scrollArea = scrollAreaRef.current

      if (noteElement && scrollArea) {
        const scrollContainer = scrollArea.querySelector(
          "[data-radix-scroll-area-viewport]",
        )
        if (scrollContainer) {
          const noteRect = noteElement.getBoundingClientRect()
          const containerRect = scrollContainer.getBoundingClientRect()
          const relativeTop = noteRect.top - containerRect.top
          const scrollTop = scrollContainer.scrollTop + relativeTop

          scrollContainer.scrollTo({
            top: scrollTop,
            behavior: "instant",
          })
        }
      }
    }
    isClickSelection.current = false
    prevSelectedNote.current = selectedNote
  }, [selectedNote])

  const handleNoteClick = (midiNote: number) => {
    isClickSelection.current = true
    onNoteSelect(midiNote)
  }

  return (
    <ScrollArea ref={scrollAreaRef} className="h-[80vh] w-full">
      <div className="grid grid-cols-6 gap-4 lg:grid-cols-12">
        {notes.map((midiNote) => {
          const isEndOfOctave = midiNote % 12 === 11 // 11 represents B in the octave
          return (
            <div
              key={midiNote}
              ref={(el) => (noteRefs.current[midiNote] = el)}
              onClick={() => handleNoteClick(midiNote)}
              className={`flex aspect-square cursor-pointer items-center justify-center rounded-md border ${
                isEndOfOctave ? "mb-8" : ""
              } ${selectedNote === midiNote ? "bg-primary" : ""}`}
            >
              <MidiNote midiNumber={midiNote} />
            </div>
          )
        })}
      </div>
    </ScrollArea>
  )
}
