import { Button } from "@/components/ui/button"
import { useColorScheme, setColorScheme } from "@/stores/appState.store"
import { Moon, Sun, Monitor } from "lucide-react"
import { motion } from "framer-motion"
import type { colorScheme } from "@/stores/appState.store"
import { useTheme } from "next-themes"
import { cn } from "@/lib/utils"
export function ThemeSwitcher({ className }: { className?: string }) {
  const { setTheme } = useTheme()
  const colorScheme = useColorScheme()

  const themes: { id: colorScheme; icon: typeof Sun }[] = [
    { id: "light", icon: Sun },
    { id: "system", icon: Monitor },
    { id: "dark", icon: Moon },
  ]

  return (
    <div
      className={cn(
        "relative flex items-center gap-2 rounded-lg bg-muted p-1",
        className,
      )}
    >
      {themes.map((theme) => {
        const Icon = theme.icon
        return (
          <Button
            key={theme.id}
            variant="ghost"
            size="icon"
            onClick={() => {
              setColorScheme(theme.id)
              setTheme(theme.id)
            }}
            className="relative z-10 hover:bg-transparent active:scale-100"
          >
            <Icon className="h-6 w-6" />
          </Button>
        )
      })}
      <motion.div
        className="absolute inset-1 z-0 rounded-xl bg-background shadow-sm"
        layoutId="activeTheme"
        transition={{ type: "spring", bounce: 0, duration: 0.4 }}
        style={{
          width: "calc(100% / 3 - 0.5rem)",
          left: `calc(${themes.findIndex((t) => t.id === colorScheme)} * (100% / 3) + 0.25rem)`,
        }}
      />
    </div>
  )
}
