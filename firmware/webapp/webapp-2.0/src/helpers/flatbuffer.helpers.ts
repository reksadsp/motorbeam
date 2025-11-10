import { Preset } from "@/models/preset.model"
import { Bank } from "@/models/presetManager.model"
import { Segment } from "@/models/segment.model"
import { GlobalSettingsModel } from "@/models/settings.model"
import { AnyMessage } from "@/types/flatbuffers/any-message"
import { BankResponse } from "@/types/flatbuffers/bank-response"
import { fbPreset } from "@/types/flatbuffers/fb-preset"
import { fbSegment } from "@/types/flatbuffers/fb-segment"
import { GlobalSettings } from "@/types/flatbuffers/global-settings"
import { HitResponse } from "@/types/flatbuffers/hit-response"
import { Message } from "@/types/flatbuffers/message"
import { PresetAndBankSelect } from "@/types/flatbuffers/preset-and-bank-select"
import { saveAllPresets } from "@/types/flatbuffers/save-all-presets"
import { saveIndividualPreset } from "@/types/flatbuffers/save-individual-preset"
import { UpdatePreset as UpdatePresetFlatbuffer } from "@/types/flatbuffers/update-preset"
import * as flatbuffers from "flatbuffers"
import { ByteBuffer } from "flatbuffers"
import { numberToBankLetter } from "../../constants"
import { ScaleName } from "@/helpers/scale.helpers"
import { progChangeCh } from "@/models/settings.model"

function convertSegmentToFlatBuffer(
  builder: flatbuffers.Builder,
  segment: Segment,
): flatbuffers.Offset {
  const colFront = segment.colorFront
    ? builder.createString(segment.colorFront)
    : 0
  const colBack = segment.colorBack
    ? builder.createString(segment.colorBack)
    : 0
  return fbSegment.createfbSegment(
    builder,
    segment.note, //note
    segment.cc, //cc
    segment.ch - 1, //ch
    segment.sendCC, //sendcc
    segment.startPosition || 0, //startIdx
    segment.width, //width
    colFront, //colFront
    colBack, //colBack
    segment.velocityMin, //veloMin
    segment.velocityMax, //veloMax
    segment.velocityCurve, //veloCurve
    segment.noteLength, //noteLength
    segment.ccMin, //ccMin
    segment.ccMax, //ccMax
    segment.ccCurve, //ccCurve
  )
}

export function convertSettingsToFlatBuffer(
  settings: GlobalSettingsModel,
): Uint8Array {
  const builder = new flatbuffers.Builder(1024 * 2)
  const winame = settings.wifiName
    ? builder.createString(settings.wifiName || "")
    : 0
  const wipass = settings.wifiPassword
    ? builder.createString(settings.wifiPassword || "")
    : 0
  const midiName = settings.midiName
    ? builder.createString(settings.midiName || "")
    : 0

  const offset = GlobalSettings.createGlobalSettings(
    builder,
    settings.sensitivity || 0,
    settings.brightnessFront || 0,
    settings.brightnessBack || 0,
    settings.sendNote || false,
    winame,
    wipass,
    midiName,
    settings.triggerThreshold || 0,
    settings.receiveProgChange || false,
    settings.usbToTrs || false,
    settings.trsToUsb || false,
    settings.trsToTrs || false,
    settings.progChangeCh || 16,
    settings.chokeThreshold || 0,
  )
  // Create Message wrapper
  const messageOffset = Message.createMessage(
    builder,
    AnyMessage.GlobalSettings,
    offset,
  )

  // Finish the buffer
  Message.finishMessageBuffer(builder, messageOffset)

  return builder.asUint8Array()
}

export function selectPresetAndBankMessageFactory(
  bankIndex: number,
  presetIndex: number,
) {
  const builder = new flatbuffers.Builder(1024 * 2)
  const presetAndBankSelectOffset =
    PresetAndBankSelect.createPresetAndBankSelect(
      builder,
      presetIndex,
      bankIndex,
    )
  const messageOffset = Message.createMessage(
    builder,
    AnyMessage.PresetAndBankSelect,
    presetAndBankSelectOffset,
  )
  Message.finishMessageBuffer(builder, messageOffset)
  return builder.asUint8Array()
}

export function convertPresetToFlatBuffer(preset: Preset): Uint8Array {
  const builder = new flatbuffers.Builder(1024 * 2)

  // Convert segments
  const segmentOffsets = preset.segments.map((segment) =>
    convertSegmentToFlatBuffer(builder, segment),
  )

  const segmentsVector = fbPreset.createFbsegmentsVector(
    builder,
    segmentOffsets,
  )
  const chokeColorOffset = builder.createString(preset.chokeColor || "")

  const presetNameOffset = preset.name ? builder.createString(preset.name) : 0
  const scaleNameOffset = preset.scaleName
    ? builder.createString(preset.scaleName)
    : 0

  // Create fbPreset
  const presetOffset = fbPreset.createfbPreset(
    builder,
    0, // index - using default
    preset.chokeActive,
    preset.chokeNote || 0,
    preset.chokeCC || 0,
    preset.chokeCh - 1 || 0, // chokech - not in original model
    preset.sendChokeNote,
    preset.sendChokePB,
    preset.sendChokeCC || false,
    chokeColorOffset,
    segmentsVector,
    preset.spacing,
    presetNameOffset,
    preset.rootNote,
    scaleNameOffset,
    preset.sendTrig,
    preset.trigNote,
    preset.trigCh - 1,
    preset.animationType,
  )

  // Create Message wrapper
  const messageOffset = Message.createMessage(
    builder,
    AnyMessage.fbPreset,
    presetOffset,
  )

  // Finish the buffer
  Message.finishMessageBuffer(builder, messageOffset)

  return builder.asUint8Array()
}

export function presetToUpdateFlatBufferMessage(
  preset: Preset,
  bankIndex: number,
  presetIndex: number,
) {
  const builder = new flatbuffers.Builder(1024 * 2)

  // Convert segments
  const segmentOffsets = preset.segments.map((segment) =>
    convertSegmentToFlatBuffer(builder, segment),
  )

  const segmentsVector = fbPreset.createFbsegmentsVector(
    builder,
    segmentOffsets,
  )
  const chokeColorOffset = builder.createString(preset.chokeColor || "")

  const presetNameOffset = preset.name ? builder.createString(preset.name) : 0
  const scaleNameOffset = preset.scaleName
    ? builder.createString(preset.scaleName)
    : 0

  // Create fbPreset
  const presetOffset = fbPreset.createfbPreset(
    builder,
    0, // index - using default
    preset.chokeActive,
    preset.chokeNote || 0,
    preset.chokeCC || 0,
    preset.chokeCh - 1 || 0,
    preset.sendChokeNote || false,
    preset.sendChokePB || false,
    preset.sendChokeCC || false,
    chokeColorOffset,
    segmentsVector,
    preset.spacing || 1,
    presetNameOffset,
    preset.rootNote,
    scaleNameOffset,
    preset.sendTrig || false,
    preset.trigNote,
    preset.trigCh - 1,
    preset.animationType,
  )

  UpdatePresetFlatbuffer.startUpdatePreset(builder)
  UpdatePresetFlatbuffer.addPresetIndex(builder, presetIndex)
  UpdatePresetFlatbuffer.addBankIndex(builder, bankIndex)
  UpdatePresetFlatbuffer.addPreset(builder, presetOffset)
  const updatePresetMessage = UpdatePresetFlatbuffer.endUpdatePreset(builder)

  // Create Message wrapper
  const messageOffset = Message.createMessage(
    builder,
    AnyMessage.UpdatePreset,
    updatePresetMessage,
  )

  // Finish the buffer
  Message.finishMessageBuffer(builder, messageOffset)

  return builder.asUint8Array()
}

export function saveIndividualPresetMessageFactory(
  bankIndex: number,
  presetIndex: number,
): Uint8Array {
  const builder = new flatbuffers.Builder(128) // Small buffer is likely sufficient

  const saveIndividualOffset = saveIndividualPreset.createsaveIndividualPreset(
    builder,
    presetIndex,
    bankIndex,
  )

  const messageOffset = Message.createMessage(
    builder,
    AnyMessage.saveIndividualPreset,
    saveIndividualOffset,
  )

  Message.finishMessageBuffer(builder, messageOffset)
  return builder.asUint8Array()
}

export function saveAllPresetsMessageFactory(): Uint8Array {
  const builder = new flatbuffers.Builder(128)

  const saveAllOffset = saveAllPresets.createsaveAllPresets(builder, true)

  const messageOffset = Message.createMessage(
    builder,
    AnyMessage.saveAllPresets,
    saveAllOffset,
  )

  Message.finishMessageBuffer(builder, messageOffset)
  return builder.asUint8Array()
}

export function messageIsBankResponse(message: Uint8Array): boolean {
  const buffer = new ByteBuffer(message)
  const messageObj = Message.getRootAsMessage(buffer)
  return messageObj.contentType() === AnyMessage.BankResponse
}

export function getMessageType(message: Uint8Array): AnyMessage {
  const buffer = new ByteBuffer(message)
  const messageObj = Message.getRootAsMessage(buffer)
  return messageObj.contentType()
}

export function messageIsPresetAndBankSelect(message: Uint8Array): boolean {
  const buffer = new ByteBuffer(message)
  const messageObj = Message.getRootAsMessage(buffer)
  return messageObj.contentType() === AnyMessage.PresetAndBankSelect
}

type PresetAndBankSelecType = {
  bankIndex: number
  presetIndex: number
}

export function convertToPresetAndBankSelect(
  message: Uint8Array,
): PresetAndBankSelecType | null {
  const buffer = new ByteBuffer(message)
  const messageObj = Message.getRootAsMessage(buffer)
  const presetAndBankSelect = messageObj.content(
    new PresetAndBankSelect(),
  ) as PresetAndBankSelect
  return {
    bankIndex: presetAndBankSelect.bankIndex(),
    presetIndex: presetAndBankSelect.presetIndex(),
  }
}

export function convertToGlobalSettings(
  message: Uint8Array,
): GlobalSettingsModel | null {
  const buffer = new ByteBuffer(message)
  const messageObj = Message.getRootAsMessage(buffer)
  const globalSettings = messageObj.content(
    new GlobalSettings(),
  ) as GlobalSettings

  return {
    sensitivity: globalSettings.sensitivity(),
    brightnessFront: globalSettings.brightnessfront(),
    brightnessBack: globalSettings.brightnessback(),
    sendNote: globalSettings.sendnote(),
    wifiName: globalSettings.wifiname() || "",
    wifiPassword: globalSettings.wifipass() || "",
    midiName: globalSettings.midiname() || "",
    triggerThreshold: globalSettings.trigthreshold(),
    receiveProgChange: globalSettings.receiveprogchange() || false,
    usbToTrs: globalSettings.usbtotrs() || false,
    trsToUsb: globalSettings.trstousb() || false,
    trsToTrs: globalSettings.trstotrs() || false,
    progChangeCh:
      (globalSettings.progchangech() as progChangeCh) || progChangeCh.ALL,
    chokeThreshold: globalSettings.chokethreshold() || 50,
  }
}

type HitResponseType = {
  segmentIndex: number
}
export function convertToHitResponse(
  message: Uint8Array,
): HitResponseType | null {
  const buffer = new ByteBuffer(message)
  const messageObj = Message.getRootAsMessage(buffer)
  const hitResponse = messageObj.content(new HitResponse()) as HitResponse
  return {
    segmentIndex: hitResponse.segmentIndex(),
  }
}

export function convertToBank(message: Uint8Array): Bank[] | null {
  // Convert Uint8Array to ByteBuffer
  const buffer = new ByteBuffer(message)

  const messageObj = Message.getRootAsMessage(buffer)
  const type = messageObj.contentType()

  if (type !== AnyMessage.BankResponse) {
    return null
  }

  const banks: Bank[] = []
  const bankResponse = messageObj.content(new BankResponse()) as BankResponse
  // let sensitivity = 0
  for (let i = 0; i < bankResponse.banksLength(); i++) {
    const bank = bankResponse.banks(i)

    if (!bank) continue
    const presets: Preset[] = []

    for (let j = 0; j < bank.presetsLength(); j++) {
      const preset = bank.presets(j, new fbPreset())!
      if (!preset) continue

      //XXX: this is a hack to get the spacing and brightness
      // i dont like this
      const firstSegment = preset.fbsegments(0, new fbSegment())!
      const secondSegment = preset.fbsegments(1, new fbSegment())!
      const spacing =
        secondSegment.startIdx() -
        firstSegment.width() -
        firstSegment.startIdx()

      const presetModel: Preset = {
        chokeActive: preset.chokeactive(),
        chokeCC: preset.chokecc(),
        chokeNote: preset.chokenote(),
        chokeColor: preset.chokecolor()?.toString() || "",
        sendChokeNote: preset.sendchokenote(),
        chokeCh: preset.chokech() + 1,
        sendChokeCC: preset.sendchokecc(),
        sendChokePB: preset.sendchokepb(),
        spacing: spacing,
        name: preset.name() as string,
        rootNote: preset.rootNote(),
        scaleName:
          typeof preset.scaleName() === "string"
            ? (preset.scaleName() as ScaleName)
            : "none",
        scalingOperations: [],

        segments: [],
        sendTrig: preset.trigactive(),
        trigNote: preset.trignote(),
        trigCh: preset.trigch() + 1,
        unsaved: false,
        animationType: preset.animation(),
        transpose: 0,
      }

      for (let i = 0; i < preset.fbsegmentsLength(); i++) {
        const segment = preset.fbsegments(i, new fbSegment())!
        const segmentModel: Segment = {
          note: segment.note(),
          cc: segment.cc(),
          ch: segment.ch() + 1,
          sendCC: segment.sendcc(),
          colorFront: segment.colFront() as string,
          colorBack: segment.colBack() as string,
          width: segment.width(),
          velocityMin: segment.veloMin(),
          velocityMax: segment.veloMax(),
          velocityCurve: segment.veloCurve(),
          noteLength: segment.noteLength(),
          ccMin: segment.ccMin(),
          ccMax: segment.ccMax(),
          ccCurve: segment.ccCurve(),
          startPosition: segment.startIdx(),
          scalingOperations: [], //XXX how do we go about this?
          colorLinked: false,
        }
        presetModel.segments.push(segmentModel)
      }
      presets.push(presetModel)
    }
    banks.push({
      name: numberToBankLetter[i],
      presets: presets,
    })
  }
  return banks
}
