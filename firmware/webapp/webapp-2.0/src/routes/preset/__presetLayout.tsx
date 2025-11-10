import { Button } from "@/components/ui/button"
import { cn } from "@/lib/utils"
import { BANK_NAME } from "@/models/presetManager.model"
import {
  setHitResponse,
  setSelectedSegment,
  useHitResponse,
  useSelectedBankNumber,
  useSelectedPresetNumber,
  useSelectedSegment,
} from "@/stores/appState.store"
import {
  markCurrentPresetSaved,
  useCurrentPreset,
  useIsPresetUnsaved,
} from "@/stores/preset.store"
import {
  createFileRoute,
  Link,
  Outlet,
  useLocation,
} from "@tanstack/react-router"
import { AnimatePresence, motion } from "framer-motion"
import { Save } from "lucide-react"
import { CSSProperties, useEffect, useRef } from "react"
import { SmallDrawerButton } from "@/components/small-drawer"
import { sendWebSocketText } from "@/stores/websocket.store"
import NumberFlow from "@number-flow/react"

export const Route = createFileRoute("/preset/__presetLayout")({
  component: () => <Layout />,
})

function EmptyPreset() {
  return (
    <div className="flex h-full flex-col items-center justify-center gap-4">
      <Button asChild variant="outline">
        <Link to="/preset/new">Create New Preset</Link>
      </Button>
      <span className="text-sm italic text-muted-foreground">or</span>
      <Button asChild variant="secondary">
        <Link to="/preset-manager">Go to Preset Manager</Link>
      </Button>
    </div>
  )
}

function SelectedSegmentLabel({
  selectedSegmentNumber,
}: {
  selectedSegmentNumber: number
}) {
  if (selectedSegmentNumber < 1) {
    return "-"
  }
  return <NumberFlow value={selectedSegmentNumber} className="inline-block" />
}

function PresetTopBar() {
  const preset = useCurrentPreset()
  const selectedBankNumber = useSelectedBankNumber()
  const selectedPresetNumber = useSelectedPresetNumber() + 1
  const selectedSegmentNumber = useSelectedSegment() + 1
  const numberOfSegments = preset?.segments.length
  const unsaved = useIsPresetUnsaved()

  return (
    <div className="w-full">
      <div className="flex w-full flex-row items-center justify-between text-sm font-bold text-muted-foreground">
        <div>
          <div className="flex w-full flex-row items-start justify-between text-sm font-bold text-muted-foreground">
            <span>
              <span>PRESET</span> #{BANK_NAME[selectedBankNumber]}:
              {selectedPresetNumber}
            </span>
          </div>
          <AnimatePresence mode="wait">
            <motion.div
              key={`preset-top-bar-${preset?.name}-${selectedPresetNumber}`}
              initial={{ opacity: 0, x: 10 }}
              animate={{ opacity: 1, x: 0 }}
              exit={{ opacity: 0, x: -10 }}
              transition={{ duration: 0.2 }}
            >
              <div className="-my-1 flex flex-row items-center text-3xl font-semibold">
                {preset?.name}
                {unsaved ? <span className="text-orange-500">*</span> : null}
              </div>
            </motion.div>
          </AnimatePresence>
        </div>
        <div className="flex h-full flex-col items-center justify-center">
          <SmallDrawerButton
            Icon={Save}
            onClick={() => {
              if (window.confirm("Are you sure you want to save the preset?")) {
                sendWebSocketText(`saveCurrentPreset`)
                markCurrentPresetSaved()
              }
            }}
            disabled={!unsaved}
          >
            <span className="text-xs">Save</span>
          </SmallDrawerButton>
        </div>
      </div>
      <div className="flex w-full flex-row items-end justify-end gap-2 text-sm font-bold text-muted-foreground">
        <span>
          <span>SEGMENT</span>{" "}
          <SelectedSegmentLabel selectedSegmentNumber={selectedSegmentNumber} />
          /{numberOfSegments}
        </span>
      </div>
    </div>
  )
}

function SegmentList() {
  const preset = useCurrentPreset()
  const location = useLocation()
  const navigate = Route.useNavigate()
  const selectedSegment = useSelectedSegment()
  const hitResponse = useHitResponse()
  const scrollContainerRef = useRef<HTMLDivElement>(null)
  const selectedSegmentRef = useRef<HTMLDivElement>(null)

  useEffect(() => {
    if (hitResponse) {
      setHitResponse(null)
    }
  }, [hitResponse])

  useEffect(() => {
    if (selectedSegmentRef.current) {
      selectedSegmentRef.current.scrollIntoView({
        behavior: "smooth",
        block: "center",
        inline: "center",
      })
    }
  }, [selectedSegment])

  return (
    <div
      ref={scrollContainerRef}
      className="flex w-full flex-row items-center gap-2 overflow-x-scroll"
    >
      {preset?.segments.map((segment, i) => (
        <div
          className="flex-shrink-0 cursor-pointer"
          key={i}
          ref={selectedSegment === i ? selectedSegmentRef : undefined}
          onClick={() => {
            setSelectedSegment(i)
            const locationIstAlreadySegment =
              location.pathname.includes("/preset/segments")
            navigate({
              to: "/preset/segments",
              replace: locationIstAlreadySegment,
            })
          }}
        >
          <Dots
            key={i}
            width={segment.width}
            selected={selectedSegment === i}
            frontColor={segment.colorFront}
            backColor={segment.colorBack}
            showHit={hitResponse === i}
          />
        </div>
      ))}
    </div>
  )
}

function Layout() {
  const preset = useCurrentPreset()

  if (!preset) {
    return <EmptyPreset />
  }

  return (
    <div className="flex flex-col gap-4">
      <PresetTopBar />
      <SegmentList />
      <Outlet />
    </div>
  )
}

interface DotsProps {
  width: number
  selected: boolean
  frontColor: string
  backColor: string
  frontOff?: boolean
  showHit?: boolean
  baseSize?: number
  className?: string
}

export function Dots({
  width,
  selected,
  frontColor,
  backColor,
  frontOff,
  showHit,
  baseSize = 0.5,
  className,
}: DotsProps) {
  const sizeUnit = "rem"
  const unitedSize = baseSize + sizeUnit
  const sizeStyle: CSSProperties = {
    width: unitedSize,
    height: unitedSize,
    flexShrink: 0,
    borderRadius: "100%",
    transition: "all 0.2s ease-in-out",
  }

  const dots = Array.from({ length: width })

  const Container = selected ? motion.div : "div"

  return (
    <Container
      style={{ columnGap: baseSize / 2 + sizeUnit }}
      className={cn(
        "box-border flex flex-row rounded-lg border-2 p-1",
        !selected && "border-transparent",
        frontOff && "!bg-transparent",
        className,
      )}
      {...(selected && {
        initial: {
          borderColor: "transparent",
        },
        animate: {
          borderColor: "hsl(var(--primary))",
          scale: [1, 1.04, 1],
        },
        transition: {
          duration: 0.4,
          scale: {
            times: [0, 0.5, 1],
            duration: 0.4,
          },
        },
      })}
    >
      {dots.map((_, index) => {
        return (
          <div key={index}>
            <div
              style={{
                ...sizeStyle,
                backgroundColor: frontColor,
                marginBottom: baseSize / 2 + sizeUnit,
              }}
              className={cn(
                frontOff && "!border-2 !bg-transparent",
                showHit && "scale-120",
              )}
            />
            <div
              style={{ ...sizeStyle, backgroundColor: backColor }}
              className={cn(showHit && "scale-120")}
            />
          </div>
        )
      })}
    </Container>
  )
}
