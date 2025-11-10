import { setSettings, useCurrentSettings } from "@/stores/settings.store"
import { createFileRoute } from "@tanstack/react-router"
import { useEffect } from "react"
import ElasticSlider from "@/components/ElasticSlider"
import { setBrightnessBack, setBrightnessFront } from "@/stores/settings.store"
// import { useSettingsStore } from "@/stores/settings.store"
import { BRIGHTNESS_HIGH, BRIGHTNESS_LOW } from "../../../constants"
export const Route = createFileRoute("/settings/brightness")({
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
    <div className="mb-8 flex w-full flex-col gap-12">
      <section className="w-full space-y-4">
        <h2 className="text-lg font-semibold">Brightness Settings</h2>

        <div className="space-y-2">
          <ElasticSlider
            title="Brightness User side"
            value={settings.brightnessFront}
            onChange={(value: number) => setBrightnessFront(value)}
            min={BRIGHTNESS_LOW}
            max={BRIGHTNESS_HIGH}
            step={1}
            mode="single"
          />
        </div>

        <div className="space-y-8">
          <ElasticSlider
            title="Brightness audience side"
            value={settings.brightnessBack}
            onChange={(value: number) => setBrightnessBack(value)}
            min={BRIGHTNESS_LOW}
            max={BRIGHTNESS_HIGH}
            step={1}
            mode="single"
          />

          <div className="mb-6 flex justify-center gap-2 text-sm font-medium">
            Set the brightness of both sides of the unit. The value also sets
            the brightness of audience side animation and the boot up animation.
            Set low to save power on portable setups.
          </div>
        </div>
      </section>
    </div>
  )
}
