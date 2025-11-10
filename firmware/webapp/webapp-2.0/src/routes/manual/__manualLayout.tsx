import { createFileRoute } from "@tanstack/react-router"
import "./manual.css"
import { Outlet } from "@tanstack/react-router"

export const Route = createFileRoute("/manual/__manualLayout")({
  component: () => (
    <div className="manual-page">
      <Outlet />
    </div>
  ),
})
