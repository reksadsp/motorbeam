const NOTES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]

export function isValidNote(note: string) {
  const regex = /^[A-Ga-g]#?[0-8]$/
  return regex.test(note)
}

function splitNote(note: string): [string, number] {
  const notePart = note.slice(0, -1).toUpperCase()
  const octavePart = parseInt(note.slice(-1))
  return [notePart, octavePart]
}

export function midiToNoteWithoutOctave(midiNumber: number) {
  const noteIndex = midiNumber % 12
  const noteString = NOTES[noteIndex]
  return noteString
}

export function midiToNote(midiNumber: number) {
  const octave = Math.floor((midiNumber - 24) / 12)
  const noteIndex = midiNumber % 12
  const noteString = NOTES[noteIndex]
  return noteString + octave
}

export function noteToMIDI(note: string, notes = NOTES) {
  const [notePart, octavePart] = splitNote(note)
  const noteIndex = notes.indexOf(notePart)

  if (noteIndex === -1) {
    throw new Error(`Invalid note: ${notePart}`)
  }

  return (octavePart + 1) * 12 + noteIndex
}

export function formatMIDI(midiNumber: number) {
  const note = midiToNote(midiNumber)

  return `${note} (${midiNumber})`
}
