import { setSettings, useCurrentSettings } from "@/stores/settings.store"
import { createFileRoute } from "@tanstack/react-router"
import { useEffect } from "react"
import ElasticSlider from "@/components/ElasticSlider"
import {
  setSensitivity,
  setTriggerThreshold,
  setChokeThreshold,
} from "@/stores/settings.store"
// import { useSettingsStore } from "@/stores/settings.store"
import {
  CHOKE_THRESHOLD_MIN,
  CHOKE_THRESHOLD_MAX,
  SENSITIVITY_MAX,
  SENSITIVITY_MIN,
  TRIGTHRESHOLD_MAX,
  TRIGTHRESHOLD_MIN,
} from "../../../constants"
export const Route = createFileRoute("/settings/sensitivity")({
  // component: () => <div>Hello /settings/sensitivity!</div>,
  component: Page,
})

function Page() {
  const settings = useCurrentSettings()

  useEffect(() => {
    setSettings(settings)
  }, [settings])

  if (!settings) return null

  return (
    <div className="mb-8 flex w-full flex-col gap-2">
      <section className="mx-auto w-full space-y-10">
        <h2 className="text-lg font-semibold">Sensitivity Settings</h2>

        <div className="mb-6 gap-2 text-sm font-medium">
          <ElasticSlider
            title="Pad Threshold"
            value={settings.sensitivity}
            onChange={(value: number) => setSensitivity(value)}
            min={SENSITIVITY_MIN}
            max={SENSITIVITY_MAX}
            step={1}
            mode="single"
          />
          <br />
          Set the threshold of the main sensor. The lower the value, the more
          sensitive the pad will be. Keep in mind, that low values can lead to
          false triggers and crosstalk between pads.
        </div>
        <hr className="my-8 border-t border-gray-300" />

        <div className="mb-6 gap-2 text-sm font-medium">
          <ElasticSlider
            title="Trigger Input Threshold"
            value={settings.triggerThreshold}
            onChange={(value: number) => setTriggerThreshold(value)}
            min={TRIGTHRESHOLD_MIN}
            max={TRIGTHRESHOLD_MAX}
            step={1}
            mode="single"
          />
          <br />
          Set the threshold of the trigger input for kick pedals or other
          trigger signals. The lower the value, the more sensitive the trigger
          input will be.
        </div>
        <hr className="my-8 border-t border-gray-300" />
        <div className="mb-6 gap-2 text-sm font-medium">
          <ElasticSlider
            title="Squeeze Threshold"
            value={settings.chokeThreshold}
            onChange={(value: number) => setChokeThreshold(value)}
            min={CHOKE_THRESHOLD_MIN}
            max={CHOKE_THRESHOLD_MAX}
            step={1}
            mode="single"
          />
          <br />
          Set the threshold for the choke gesture detection. The lower the
          value, the more sensitive the choke input will be.
        </div>
      </section>
    </div>
  )
}
