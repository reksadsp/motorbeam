import { FileRouteTypes } from "@/routeTree.gen"
import { toggleMenu, useIsMenuOpen } from "@/stores/appState.store"
import { Link, useNavigate } from "@tanstack/react-router"
import { motion } from "framer-motion"
import {
  ArrowUpRight,
  Book,
  Globe,
  Instagram,
  Library,
  Plus,
  Settings,
  X,
  Zap,
} from "lucide-react"
import { useEffect } from "react"
import { Button } from "./ui/button"
import { ThemeSwitcher } from "@/components/theme-switcher"

// Animation variants
const item = {
  hidden: { y: 20, opacity: 0 },
  show: {
    y: 0,
    opacity: 1,
    transition: {
      type: "spring",
      stiffness: 600,
      damping: 80,
    },
  },
}

interface MenuItemProps {
  number: string
  title: string
  description?: string
  gridArea?: string
  href: FileRouteTypes["to"]
  onClick?: () => void | boolean
  icon: React.ReactNode
}

function MenuItem({
  number,
  title,
  description,
  gridArea,
  href,
  onClick,
  icon,
}: MenuItemProps) {
  const navigate = useNavigate()
  const handleClick = (event: React.MouseEvent) => {
    if (onClick) {
      const result = onClick()
      // If onClick returns false, prevent navigation
      if (result === false) {
        event.preventDefault()
        navigate({ to: "/preset" })
      }
    }
    toggleMenu()
  }

  return (
    <motion.div
      className="relative transition-all duration-100"
      style={{ gridArea }}
      whileTap={{ scale: 0.98 }}
    >
      <Link to={href} className="block h-full w-full" onClick={handleClick}>
        <motion.div
          variants={item}
          className="flex h-full w-full cursor-pointer flex-col items-start justify-between p-4 text-muted-foreground [&>*]:text-muted-foreground"
        >
          <div className="flex w-full items-start justify-between">
            <p className="text-xl font-thin">{number.padStart(2, "0")}</p>
            <div className="text-muted-foreground/50">{icon}</div>
          </div>
          <div className="flex flex-col gap-2">
            <p className="text-lg font-semibold lg:text-xl">{title}</p>
            {description ? (
              <p className="text-sm text-muted-foreground">{description}</p>
            ) : null}
          </div>
        </motion.div>
      </Link>
    </motion.div>
  )
}

export default function FullScreenMenu() {
  const isOpen = useIsMenuOpen()

  useEffect(() => {
    const handleEscape = (e: KeyboardEvent) => {
      if (e.key === "Escape" && isOpen) {
        toggleMenu()
      }
    }

    window.addEventListener("keydown", handleEscape)
    return () => window.removeEventListener("keydown", handleEscape)
  }, [isOpen])

  // Handle modal behavior
  useEffect(() => {
    if (isOpen) {
      document.body.style.overflow = "hidden"
    } else {
      document.body.style.overflow = "unset"
    }
    return () => {
      document.body.style.overflow = "unset"
    }
  }, [isOpen])

  const container = {
    hidden: { opacity: 0 },
    show: {
      opacity: 1,
      transition: {
        staggerChildren: 0.05,
        delayChildren: 0.1,
      },
    },
  }

  return (
    <>
      {/* Full-screen menu overlay */}
      <div
        className={`fixed inset-0 z-30 transform overflow-hidden bg-background transition-transform duration-300 ease-in-out ${
          isOpen ? "translate-y-0" : "-translate-y-full"
        }`}
        aria-modal="true"
        role="dialog"
      >
        {/* Close button */}
        <Button
          size="icon"
          className="absolute right-4 top-4 z-50"
          onClick={toggleMenu}
        >
          <X className="h-6 w-6" />
        </Button>
        <motion.div
          variants={container}
          initial="hidden"
          animate={isOpen ? "show" : "hidden"}
          className="grid h-full w-full grid-cols-2 grid-rows-[4fr_4fr_4fr_0.2fr] gap-6 overflow-hidden bg-transparent p-3 pb-4 pt-[4.5rem] lg:p-6 lg:pt-20 [&>*]:rounded-[1.5em] [&>*]:border"
          style={{
            gridTemplateAreas:
              '"current new" "lib lib" "manual settings" "links links"',
            gridAutoRows: "minmax(min-content, auto)",
          }}
        >
          <MenuItem
            number="1"
            title="Current"
            description="This is the current preset"
            gridArea="current"
            href="/preset"
            icon={<Zap className="h-5 w-5" />}
          />
          <MenuItem
            number="2"
            title="New"
            description="Create a new preset"
            gridArea="new"
            href="/preset/new"
            icon={<Plus className="h-5 w-5" />}
            onClick={() => {
              const confirmed = window.confirm(
                "Initialising the preset will overwrite the current one. Are you sure you want to make a new preset on this preset-slot?",
              )
              if (!confirmed) {
                return false
              }
              // Otherwise, allow navigation
            }}
          />
          <MenuItem
            number="3"
            title="Library"
            description="Browse all your presets"
            gridArea="lib"
            href="/preset-manager"
            icon={<Library className="h-5 w-5" />}
          />
          <MenuItem
            number="4"
            title="Manual"
            description="Read the documentation"
            gridArea="manual"
            href="/manual"
            icon={<Book className="h-5 w-5" />}
          />
          <MenuItem
            number="5"
            title="Settings"
            description="Configure your preferences"
            gridArea="settings"
            href="/settings"
            icon={<Settings className="h-5 w-5" />}
          />
          <div
            className="flex max-h-full flex-row items-center gap-6 border-none !bg-transparent text-muted-foreground"
            title="Links"
            style={{ gridArea: "links" }}
          >
            <a
              href="https://www.instagram.com/afk.audio/"
              target="_blank"
              rel="noreferrer"
              className="flex flex-1 items-center justify-center gap-2 rounded-2xl bg-muted p-4"
            >
              <Instagram className="" strokeWidth={1} />
              <ArrowUpRight className="" strokeWidth={1} />
            </a>
            <a
              href="https://afk-audio.de/"
              rel="noreferrer"
              target="_blank"
              className="flex flex-1 items-center justify-center gap-2 rounded-2xl bg-muted p-4"
            >
              <Globe className="" strokeWidth={1} />
              <ArrowUpRight className="" strokeWidth={1} />
            </a>
            <ThemeSwitcher className="flex-2 h-full rounded-2xl" />
          </div>
        </motion.div>
      </div>
    </>
  )
}
