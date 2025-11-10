import { z } from "zod"

const MAJOR_SCALE = [0, 2, 4, 5, 7, 9, 11]
const MINOR_SCALE = [0, 2, 3, 5, 7, 8, 10]
const CHROMATIC_SCALE = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11]
const HARMONIC_MINOR_SCALE = [0, 2, 3, 5, 7, 8, 11]
const MELODIC_MINOR_SCALE = [0, 2, 3, 5, 7, 9, 11]
const MINOR_PENTATONIC_SCALE = [0, 3, 5, 7, 10]
const MINOR_BLUES_SCALE = [0, 3, 5, 6, 7, 10]
const IONIAN_SCALE = MAJOR_SCALE
const DORIAN_SCALE = [0, 2, 3, 5, 7, 9, 10]
const PHRYGIAN_SCALE = [0, 1, 3, 5, 7, 8, 10]
const LYDIAN_SCALE = [0, 2, 4, 6, 7, 9, 11]
const MIXOLYDIAN_SCALE = [0, 2, 4, 5, 7, 9, 10]
const AEOLIAN_SCALE = MINOR_SCALE
const LOCRIAN_SCALE = [0, 1, 3, 5, 6, 8, 10]
const HM5_SCALE = [0, 2, 3, 5, 6, 8, 10]

export const ScaleNameSchema = z.enum([
  "major",
  "minor",
  "chromatic",
  "harmonic minor",
  "melodic minor",
  "minor pentatonic",
  "minor blues",
  "ionian",
  "dorian",
  "phrygian",
  "lydian",
  "mixolydian",
  "aeolian",
  "locrian",
  "hm5",
])
export type ScaleName = z.infer<typeof ScaleNameSchema>

export const ExtendedScaleNameSchema = ScaleNameSchema.or(z.literal("none"))
export type ExtendedScaleName = z.infer<typeof ExtendedScaleNameSchema>

const SCALE_MAP: Record<ScaleName, number[]> = {
  major: MAJOR_SCALE,
  minor: MINOR_SCALE,
  chromatic: CHROMATIC_SCALE,
  "harmonic minor": HARMONIC_MINOR_SCALE,
  "melodic minor": MELODIC_MINOR_SCALE,
  "minor pentatonic": MINOR_PENTATONIC_SCALE,
  "minor blues": MINOR_BLUES_SCALE,
  ionian: IONIAN_SCALE,
  dorian: DORIAN_SCALE,
  phrygian: PHRYGIAN_SCALE,
  lydian: LYDIAN_SCALE,
  mixolydian: MIXOLYDIAN_SCALE,
  aeolian: AEOLIAN_SCALE,
  locrian: LOCRIAN_SCALE,
  hm5: HM5_SCALE,
}

/**
 * Return a new array with every interval in `scale` shifted by `root` (0-11),
 * values wrapped into one octave (mod 12).
 */
export function transposeScale(scale: number[], root: number): number[] {
  const r = ((root % 12) + 12) % 12 // force 0-11
  return scale.map((iv) => (iv + r) % 12).sort((a, b) => a - b)
}

export function getScaleByName(name: ScaleName): number[] {
  return SCALE_MAP[name.toLowerCase() as ScaleName]
}

/**
 * Get a scale interval list by name and (optionally) transpose it by `root`.
 *
 * @param name - the scale identifier
 * @param root - 0–11 semitone offset (default 0 → C)
 */
export function getScale(name: ScaleName, root: number = 0): number[] {
  const base = SCALE_MAP[name.toLowerCase() as ScaleName]
  return root ? transposeScale(base, root) : base.slice()
}

// convenient list for UIs
export const SCALE_NAMES: ScaleName[] = Object.keys(SCALE_MAP) as ScaleName[]

// ────────────────────────────────────────────────────────────
// Interval navigation with root support
// ────────────────────────────────────────────────────────────
function absoluteScale(scale: number[], root: number): number[] {
  return root ? transposeScale(scale, root) : scale
}

export function getNextScaleNote(
  midiNote: number,
  scale: number[] | ScaleName,
  root: number = 0,
): number {
  const _scale = typeof scale === "string" ? getScaleByName(scale) : scale
  const absScale = absoluteScale(_scale, root)
  const octaveBase = midiNote - (midiNote % 12)
  const noteInOctave = midiNote % 12

  let idx = -1
  for (let i = 0; i < absScale.length; i++) {
    if (absScale[i] <= noteInOctave) idx = i
    else break
  }

  const nextIdx = idx + 1
  return nextIdx >= absScale.length
    ? octaveBase + 12 + absScale[0]
    : octaveBase + absScale[nextIdx]
}

export function getPreviousScaleNote(
  midiNote: number,
  scale: number[] | ScaleName,
  root: number = 0,
): number {
  const _scale = typeof scale === "string" ? getScaleByName(scale) : scale
  const absScale = absoluteScale(_scale, root)
  const octaveBase = midiNote - (midiNote % 12)
  const noteInOctave = midiNote % 12

  let idx = -1
  for (let i = 0; i < absScale.length; i++) {
    if (absScale[i] <= noteInOctave) idx = i
    else break
  }

  const prevIdx = idx - 1
  return prevIdx < 0
    ? octaveBase - 12 + absScale[absScale.length - 1]
    : octaveBase + absScale[prevIdx]
}

/**
 * True if `midiNote` is inside `scale` when the scale is transposed by `root`.
 */
export function noteInScale(
  midiNote: number,
  scale: number[],
  root: number = 0,
): boolean {
  const abs = root ? transposeScale(scale, root) : scale
  return abs.includes(midiNote % 12)
}

/**
 * Quantise a MIDI note onto a scale.
 *
 * @param midiNote - note to quantise (0-127)
 * @param scale    - interval list (e.g. MAJOR_SCALE)
 * @param root     - root transposition 0-11 (default 0)
 * @param mode     - "up" → next, "down" → previous, "nearest" → closest (ties favour up)
 */
export function quantizeNote(
  midiNote: number,
  scale: number[] | ScaleName,
  root: number = 0,
  mode: "up" | "down" | "nearest" = "up",
): number {
  const _scale = typeof scale === "string" ? getScaleByName(scale) : scale
  if (noteInScale(midiNote, _scale, root)) return midiNote

  const up = getNextScaleNote(midiNote, scale, root)
  const down = getPreviousScaleNote(midiNote, scale, root)

  switch (mode) {
    case "up":
      return up
    case "down":
      return down
    case "nearest":
    default:
      return midiNote - down <= up - midiNote ? down : up
  }
}

export {
  AEOLIAN_SCALE,
  CHROMATIC_SCALE,
  DORIAN_SCALE,
  HARMONIC_MINOR_SCALE,
  HM5_SCALE,
  IONIAN_SCALE,
  LOCRIAN_SCALE,
  LYDIAN_SCALE,
  MAJOR_SCALE,
  MELODIC_MINOR_SCALE,
  MINOR_BLUES_SCALE,
  MINOR_PENTATONIC_SCALE,
  MINOR_SCALE,
  MIXOLYDIAN_SCALE,
  PHRYGIAN_SCALE,
}
