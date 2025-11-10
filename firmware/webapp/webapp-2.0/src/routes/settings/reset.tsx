import { Button } from "@/components/ui/button"
import { createFileRoute } from "@tanstack/react-router"
import { sendWebSocketText } from "@/stores/websocket.store"
// import { ArrowLeftIcon } from "lucide-react"
// import { Link } from "@tanstack/react-router"
export const Route = createFileRoute("/settings/reset")({
  component: () => <Reset />,
})

// function SettingsHeader({ title }: { title: string }) {
//   return (
//     <div className="flex items-center justify-end">
//       <Button variant="ghost" size="icon">
//         <Link to="/settings">
//           <ArrowLeftIcon className="h-4 w-4" />
//         </Link>
//       </Button>
//       <div className="absolute left-1/2 -translate-x-1/2 flex-col">
//         <div className="-mb-1 text-xs font-light uppercase text-muted-foreground">
//           SETTINGS
//         </div>
//         <div className="text-xl font-light uppercase">{title}</div>
//       </div>
//     </div>
//   )
// }

// function ResetSettings() {
//   return (
//     <div className="flex h-full w-full flex-col">
//       <SettingsHeader title="Reset" />
//     </div>
//   )
// }

function Reset() {
  return (
    <div className="mb-4 flex flex-col gap-8">
      <p className="text-sm text-muted-foreground">
        This will reset the flash memory to factory defaults. This will delete
        all your data and settings. This is irreversible.
      </p>
      <Button
        className="h-16 w-full rounded-2xl bg-red-500 text-lg font-semibold"
        onClick={() => sendWebSocketText("resetRequest")}
      >
        RESET FLASH
      </Button>
    </div>
  )
}
