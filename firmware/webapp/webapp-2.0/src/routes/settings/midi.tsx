import { createFileRoute } from "@tanstack/react-router"
import { useState, useEffect } from "react"
import {
  setMidiName,
  setSettings,
  useCurrentSettings,
  setReceiveProgChange,
  setUsbToTrs,
  setTrsToUsb,
  setTrsToTrs,
  setProgChangeCh,
} from "@/stores/settings.store"
import { Input } from "@/components/ui/input"
import { SmallDrawerButton } from "@/components/small-drawer"
import { ProgChangeSelector } from "@/routes/preset/__presetLayout/segments"
import { Toggle } from "@/components/Toggle"
import { Upload } from "lucide-react"
export const Route = createFileRoute("/settings/midi")({
  component: Page,
})

function Page() {
  const settings = useCurrentSettings()
  const [renameInput, setRenameInput] = useState(settings?.midiName || "")
  //  const [setShowRenameView] = useState(false)
  useEffect(() => {
    setSettings(settings)
  }, [settings])

  if (!settings) return null

  return (
    <>
      <div className="mb-8 mt-4 flex w-full flex-col gap-4 text-xs">
        <h2 className="text-lg font-semibold">MIDI Settings</h2>
        <br></br>
        <p className="mb-4 flex justify-center gap-6 text-center text-sm font-medium">
          MIDI Name
        </p>
        <Input
          value={renameInput}
          onChange={(e) => setRenameInput(e.target.value)}
          className="mb-4"
        />
        <div className="flex flex-row gap-6">
          <SmallDrawerButton
            key="back"
            onClick={() => setMidiName(renameInput)}
            Icon={Upload}
            variant="secondary"
          >
            Set Midi Name
          </SmallDrawerButton>
        </div>
        Set the MIDI name of the device. This will be used to identify the
        device in your DAW or MIDI software.
        <br></br>
        <br></br>
        <hr className="my-8 border-t border-gray-300" />
        <p className="mb-6 flex justify-center gap-6 text-center text-sm font-medium">
          Program Change
        </p>
        <Toggle
          title="Receive Program Change"
          checked={settings.receiveProgChange || false}
          onCheckedChange={(checked) => setReceiveProgChange(checked)}
        />
        {settings.receiveProgChange ? (
          <ProgChangeSelector
            label="Program Change Channel"
            value={settings.progChangeCh}
            onChange={setProgChangeCh}
          />
        ) : null}
        Enables the device to receive program change messages from a MIDI
        controller or DAW. This allows you to change presets remotely.
        <br></br>
        <br></br>
        <hr className="my-8 border-t border-gray-300" />
        <p className="mb-6 flex justify-center gap-6 text-center text-sm font-medium">
          MIDI through routing
        </p>
        <Toggle
          title="USB to TRS"
          checked={settings.usbToTrs || false}
          onCheckedChange={(checked) => setUsbToTrs(checked)}
        />
        Enables the device to forward MIDI messages from USB to TRS (DIN MIDI
        OUTPUT).
        <br></br>
        <Toggle
          title="TRS to USB"
          checked={settings.trsToUsb || false}
          onCheckedChange={(checked) => setTrsToUsb(checked)}
        />
        Enables the device to forward MIDI messages from TRS (DIN MIDI INPUT) to
        USB.
        <br></br>
        <Toggle
          title="TRS to TRS"
          checked={settings.trsToTrs || false}
          onCheckedChange={(checked) => setTrsToTrs(checked)}
        />
        Enables the device to forward MIDI messages from TRS (DIN MIDI INPUT) to
        TRS (DIN MIDI OUTPUT).
      </div>
    </>
  )
}
