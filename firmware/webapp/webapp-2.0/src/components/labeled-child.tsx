import { SettingsLabel } from "@/components/settings-label"

export function LabeledChild({
  label,
  children,
}: {
  label: string
  children: React.ReactNode
}) {
  return (
    <div className="flex flex-col gap-1">
      <SettingsLabel label={label} />
      <div>{children}</div>
    </div>
  )
}
