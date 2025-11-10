import { GlobalSettingsModel } from "@/models/settings.model"
import { Preset, AnimationType } from "@/models/preset.model"
import { CurveType, Segment } from "@/models/segment.model"

export const NUM_LEDS = 72

export const BRIGHTNESS_LOW = 0
export const BRIGHTNESS_HIGH = 100

export const MAX_SEGMENTS = 12
export const MIN_SEGMENTS = 2

export const MAX_SPACING = 3
export const MIN_SPACING = 0

export const MAX_NOTE = 127
export const MIN_NOTE = 0

export const MAX_CHANNEL = 16
export const MIN_CHANNEL = 1

export const DEBAUNCE_TIME = 40

export const MAX_NOTE_LENGTH = 100
export const MIN_NOTE_LENGTH = 1

export const MAX_VELOCITY = 127
export const MIN_VELOCITY = 0

export const MAX_CC = 127
export const MIN_CC = 0

export const MAX_WIDTH = 10
export const MIN_WIDTH = 0

export const bankLetterToNumber: Record<string, number> = {
  a: 0,
  b: 1,
  c: 2,
  d: 3,
  e: 4,
  f: 5,
  g: 6,
  h: 7,
}

export const numberToBankLetter: Record<number, string> = Object.fromEntries(
  Object.entries(bankLetterToNumber).map(([k, v]) => [v, k]),
)

export const CHOKE_CC_MIN = 0
export const CHOKE_CC_MAX = 127

export const CHOKE_NOTE_MIN = 0
export const CHOKE_NOTE_MAX = 127

export const CHOKE_THRESHOLD_MIN = 0
export const CHOKE_THRESHOLD_MAX = 127

export const SENSITIVITY_MIN = 1
export const SENSITIVITY_MAX = 50

export const TRIGTHRESHOLD_MIN = 1
export const TRIGTHRESHOLD_MAX = 1200

export const HOST = "drumbeam.local" //for direkt WIFI

// export const HOST = "192.168.120.50" //use IP from intitial Log for Local WIFI(Debug mode)

export const WEBSOCKET_URL = `ws://${HOST}/ws`

export const DEFAULT_CHOKE_COLOR = "#FF0000"

export const DEFAULT_MAX_MISSED_PONGS = 2
export const DEFAULT_PING_INTERVAL_TIME = 2000

export const DEFAULT_SETTINGS: GlobalSettingsModel = {
  sensitivity: 25,
  brightnessFront: 50,
  brightnessBack: 50,
  sendNote: true,
  wifiName: "Drumbeam",
  wifiPassword: "supersafe",
  midiName: "drumbeam",
  triggerThreshold: 1200,
  receiveProgChange: false,
  usbToTrs: false,
  trsToUsb: true,
  trsToTrs: true,
  progChangeCh: 16,
  chokeThreshold: 50,
}

export const DEFAULT_PRESET: Preset = {
  name: "New Preset",
  segments: [],
  spacing: 1,
  scalingOperations: [],
  transpose: 0,
  rootNote: 0,
  scaleName: "none",
  chokeActive: false,
  chokeCC: 20,
  sendChokeCC: false,
  sendChokePB: false,
  chokeNote: 36,
  sendChokeNote: false,
  chokeCh: 5,
  chokeColor: DEFAULT_CHOKE_COLOR,
  trigCh: 10,
  trigNote: 48,
  sendTrig: false,
  unsaved: false,
  animationType: AnimationType.HIGHLIGHT,
}

export const DEFAULT_SEGMENT: Segment = {
  width: 1,
  cc: 0,
  note: 60,
  ch: 1,
  sendCC: false,
  noteLength: 1,
  colorFront: "#FF0000",
  colorBack: "#FF0000",
  colorLinked: true,
  velocityMin: 0,
  velocityMax: 127,
  velocityCurve: CurveType.LINEAR,
  ccMin: 0,
  ccMax: 127,
  ccCurve: CurveType.LINEAR,

  startPosition: 0,
  scalingOperations: [],
}
