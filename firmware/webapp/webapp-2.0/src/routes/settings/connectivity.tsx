import { useState, useEffect } from "react"
import {
  setSettings,
  setWifiName,
  setWifiPass,
  useCurrentSettings,
} from "@/stores/settings.store"
import { Input } from "@/components/ui/input"
import { SmallDrawerButton } from "@/components/small-drawer"
import { Upload } from "lucide-react"
import { createFileRoute } from "@tanstack/react-router"

export const Route = createFileRoute("/settings/connectivity")({
  component: Page,
})

function Page() {
  const settings = useCurrentSettings()
  const [renameInput, setRenameInput] = useState(settings?.wifiName || "")
  const [renameInputWifi, setRenameInputWifi] = useState(
    settings?.wifiPassword || "",
  )
  //  const [setShowRenameView] = useState(false)
  useEffect(() => {
    setSettings(settings)
  }, [settings])

  if (!settings) return null

  return (
    <>
      <div className="mb-8 flex w-full flex-col gap-4">
        <section className="mx-auto w-full space-y-10">
          <h2 className="text-lg font-semibold">Network Settings</h2>

          <p className="select-none text-center text-gray-300">WIFI name</p>
          <Input
            value={renameInput}
            onChange={(e) => setRenameInput(e.target.value)}
            className="mb-4"
          />

          <div className="mb-4 flex-row gap-2 text-xs">
            <SmallDrawerButton
              key="back"
              onClick={() => setWifiName(renameInput)}
              Icon={Upload}
              variant="secondary"
            >
              Set WIFI Name
            </SmallDrawerButton>
            <br />
            Set the WIFI name of the device. This name will be displayed in the
            local networks of your end devices. Changes will occur after a
            reboot of the device.
          </div>

          <br />
          <hr className="my-8 border-t border-gray-300" />
          <p className="select-none text-center text-gray-300">WIFI password</p>
          <Input
            value={renameInputWifi}
            onChange={(e) => setRenameInputWifi(e.target.value)}
            className="mb-4"
          />
          <div className="mb-4 flex-row gap-2 text-xs">
            <SmallDrawerButton
              key="back"
              onClick={() => setWifiPass(renameInputWifi)}
              disabled={renameInputWifi.length < 8}
              Icon={Upload}
              variant="secondary"
            >
              Set WIFI Password
            </SmallDrawerButton>
            <br />
            <p className="select-none text-gray-300">
              The WIFI password must be at least 8 characters long. Changes will
              occur after a reboot of the device.
            </p>
          </div>
        </section>
      </div>
    </>
  )
}
