import { useId } from "react"
import { ChevronDown } from "lucide-react"
import { cn } from "@/lib/utils"
interface SelectionProps {
  value: string
  options: string[] | Record<string, string>
  onChange: (value: string) => void
  className?: string
}
export function Selection({
  value,
  options,
  onChange,
  className,
}: SelectionProps) {
  const uuid = useId()

  return (
    <div className="relative flex flex-row items-center text-sm text-muted-foreground hover:cursor-pointer">
      <select
        id={uuid}
        className={cn(
          "w-full appearance-none rounded-xl border bg-transparent px-3 py-3 pr-10 focus:outline-none",
          className,
        )}
        onChange={(e) => {
          onChange(e.target.value)
        }}
        value={value}
      >
        {Array.isArray(options)
          ? options.map((option) => (
              <option className="!w-10" key={option} value={option}>
                {option}
              </option>
            ))
          : null}
        {!Array.isArray(options)
          ? Object.entries(options).map(([key, value]) => (
              <option className="!w-10" key={key} value={key}>
                {value}
              </option>
            ))
          : null}
      </select>
      <div className="pointer-events-none absolute right-3 inline-flex items-center">
        <ChevronDown className="size-5" strokeWidth={1} />
      </div>
    </div>
  )
}
