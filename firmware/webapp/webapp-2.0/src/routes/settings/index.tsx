// import ElasticSlider from "@/components/ElasticSlider"
// import Sheet from "@/components/sheet"
// import { Button } from "@/components/ui/button"
// import { createSensitivityMessage } from "@/helpers/flatbuffer.helpers"
// import { useSensi } from "@/stores/appState.store"
// import {
//   // sendWebSocketBuffer,
//   sendWebSocketText,
// } from "@/stores/websocket.store"
import { createFileRoute } from "@tanstack/react-router"
import { ArrowRightIcon } from "lucide-react"
// import { SENSITIVITY_MAX } from "../../../constants"
// import { SENSITIVITY_MIN } from "../../../constants"
// import { useThrottle } from "@uidotdev/usehooks"
// import {  useState } from "react"
import { Link } from "@tanstack/react-router"

export const Route = createFileRoute("/settings/")({
  component: SettingsComponent,
})

const settings = [
  {
    title: "Sensitivity",
    link: "/settings/sensitivity",
  },
  {
    title: "Brightness",
    link: "/settings/brightness",
  },
  {
    title: "Network",
    link: "/settings/connectivity",
  },

  {
    title: "MIDI",
    link: "/settings/midi",
  },
  {
    title: "Reset",
    link: "/settings/reset",
  },
]

function SettingItem({ title, link }: { title: string; link: string }) {
  return (
    <Link
      to={link}
      className="group flex h-12 w-full items-center rounded-lg px-1 py-1 text-lg font-light uppercase"
    >
      <div>{title}</div>
      <ArrowRightIcon className="ml-auto h-4 w-4" />
    </Link>
  )
}

function SettingsComponent() {
  return (
    <div className="flex h-full w-full flex-col">
      <h1 className="mb-4 text-2xl font-light uppercase">Settings</h1>
      <div className="flex w-full flex-col justify-between gap-4">
        {settings.map((setting) => (
          <SettingItem
            key={setting.title}
            title={setting.title}
            link={setting.link}
          />
        ))}
      </div>
    </div>
  )
}
