import { createFileRoute } from "@tanstack/react-router"

import { Selection } from "@/components/select"
import { SmallDrawer, SmallDrawerButton } from "@/components/small-drawer"
import { Button } from "@/components/ui/button"
import { Input } from "@/components/ui/input"
import { Separator } from "@/components/ui/separator"
import type { BeamFile } from "@/helpers/fileHelper"
import { parseFileFromJson } from "@/helpers/fileHelper"
import {
  saveAllPresetsMessageFactory,
  saveIndividualPresetMessageFactory,
  selectPresetAndBankMessageFactory,
} from "@/helpers/flatbuffer.helpers"
import { cn } from "@/lib/utils"
import { Preset } from "@/models/preset.model"
import {
  setSelectedBankNumber,
  setSelectedPresetNumber,
  useAppStateStore,
  useSelectedBankNumber,
  useSelectedPresetNumber,
} from "@/stores/appState.store"
import { setPreset } from "@/stores/preset.store"
import {
  copyPreset,
  deletePreset,
  exportAllBanksAsJson,
  exportBankByIndex,
  exportCurrentBankAsJson,
  exportPresetByIndex,
  importBanksFromJson,
  pastePreset,
  renamePreset,
  selectNextBank,
  selectPrevBank,
  updatePreset,
  usePresetInCache,
  usePresetManagerStore,
  useSelectedBank,
} from "@/stores/presetManager.store"
import { sendWebSocketBuffer } from "@/stores/websocket.store"
import {
  ArrowLeft,
  ArrowRight,
  ClipboardCopy,
  ClipboardPaste,
  Download,
  Eye,
  FileIcon,
  FileStack,
  MoreVertical,
  Pencil,
  Plus,
  Save,
  Trash2,
  Upload,
} from "lucide-react"
import { useEffect, useMemo, useState } from "react"
import { numberToBankLetter } from "../../../constants"

function DownloadDrawer() {
  const [showBankSelector, setShowBankSelector] = useState(false)
  const [showPresetSelector, setShowPresetSelector] = useState(false)
  const banks = usePresetManagerStore((state) => state.banks)
  const selectedBankIndex = useSelectedBankNumber()
  const currentBank = banks[selectedBankIndex]

  return (
    <SmallDrawer
      title="Save to file"
      subtitle="Choose what you want to save"
      trigger={
        <Button variant="ghost" size="icon">
          <Download />
        </Button>
      }
      onOpenChange={(open) => {
        if (!open) {
          setShowBankSelector(false)
          setShowPresetSelector(false)
        }
      }}
    >
      {showBankSelector ? (
        <>
          <SmallDrawerButton
            onClick={() => setShowBankSelector(false)}
            Icon={ArrowLeft}
            variant="outline"
          >
            Back
          </SmallDrawerButton>
          <div className="flex flex-col gap-2">
            {banks.map((bank, index) => (
              <SmallDrawerButton
                key={index}
                onClick={() => exportBankByIndex(index)}
                Icon={Download}
              >
                {numberToBankLetter[index]}
              </SmallDrawerButton>
            ))}
          </div>
        </>
      ) : showPresetSelector ? (
        <>
          <SmallDrawerButton
            onClick={() => setShowPresetSelector(false)}
            Icon={ArrowLeft}
            variant="outline"
          >
            Back
          </SmallDrawerButton>
          <div className="flex flex-col gap-8">
            {currentBank ? (
              <div key={selectedBankIndex} className="mb-4">
                <div className="font-semibold">
                  {numberToBankLetter[selectedBankIndex]}
                </div>
                <div className="flex flex-col gap-2 pl-4">
                  {currentBank.presets.map((preset, presetIndex) => (
                    <SmallDrawerButton
                      key={presetIndex}
                      onClick={() =>
                        exportPresetByIndex(selectedBankIndex, presetIndex)
                      }
                      Icon={Download}
                    >
                      {preset.name}
                    </SmallDrawerButton>
                  ))}
                </div>
              </div>
            ) : (
              <div>No presets</div>
            )}
          </div>
        </>
      ) : (
        <>
          <SmallDrawerButton onClick={exportCurrentBankAsJson} Icon={FileIcon}>
            Current Bank
          </SmallDrawerButton>
          <SmallDrawerButton onClick={exportAllBanksAsJson} Icon={FileStack}>
            Export All Banks
          </SmallDrawerButton>
          <SmallDrawerButton
            onClick={() => setShowBankSelector(true)}
            Icon={ArrowRight}
          >
            Select a bank
          </SmallDrawerButton>
          <SmallDrawerButton
            onClick={() => setShowPresetSelector(true)}
            Icon={ClipboardCopy}
          >
            Select a preset
          </SmallDrawerButton>
        </>
      )}
    </SmallDrawer>
  )
}

function UploadDrawer() {
  const [pickedFile, setPickedFile] = useState<File | null>(null)
  const [parsedFile, setParsedFile] = useState<BeamFile | null>(null)
  const [fileError, setFileError] = useState<string | null>(null)

  const banks = usePresetManagerStore((state) => state.banks)
  const selectedBankIndex = useSelectedBankNumber()
  const [targetBankIndex, setTargetBankIndex] =
    useState<number>(selectedBankIndex)
  const [targetPresetIndex, setTargetPresetIndex] = useState<number>(0)

  const triggerElement = useMemo(
    () => (
      <div className="relative">
        <Input
          type="file"
          accept=".beam"
          className="hidden"
          onChange={(e) => {
            const f = e.target.files?.[0]
            if (f) setPickedFile(f)
          }}
        />
        <Button
          variant="ghost"
          size="icon"
          onClick={() =>
            (
              document.querySelector('input[type="file"]') as HTMLInputElement
            )?.click()
          }
        >
          <Upload />
        </Button>
      </div>
    ),
    [],
  )

  useEffect(() => {
    if (!pickedFile) return
    setParsedFile(null) // Reset parsed state while reading
    setFileError(null) // Reset error state
    const reader = new FileReader()
    reader.onload = () => {
      const text = reader.result as string
      const result = parseFileFromJson(text)
      if (result) {
        setParsedFile(result)
        // Reset target indices when a new file is parsed
        setTargetBankIndex(selectedBankIndex)
        setTargetPresetIndex(0)
      } else {
        setFileError("Invalid .beam file")
        setParsedFile(null)
      }
    }
    reader.onerror = () => {
      setFileError("Failed to read file")
      setParsedFile(null)
    }
    reader.readAsText(pickedFile)
  }, [pickedFile, selectedBankIndex])

  const handleClose = () => {
    setPickedFile(null)
    setParsedFile(null)
    setFileError(null)
  }

  const handleImport = () => {
    if (!parsedFile) return

    if (parsedFile.type === "multipleBanks") {
      // Existing function handles replacing all banks
      importBanksFromJson(JSON.stringify(parsedFile))

      // Mark all imported presets as unsaved
      usePresetManagerStore.setState((state) => {
        state.banks.forEach((bank) => {
          bank.presets.forEach((preset) => {
            preset.unsaved = true
          })
        })
      })
    } else if (parsedFile.type === "bank") {
      // Replace bank at targetBankIndex
      usePresetManagerStore.setState((state) => {
        state.banks[targetBankIndex] = parsedFile.bank
        // Mark all presets in the imported bank as unsaved
        state.banks[targetBankIndex].presets.forEach((preset) => {
          preset.unsaved = true
        })
      })
    } else if (parsedFile.type === "preset") {
      usePresetManagerStore.setState((state) => {
        const targetBank = state.banks[targetBankIndex]
        targetBank.presets[targetPresetIndex] = parsedFile.preset
        // Mark the imported preset as unsaved
        targetBank.presets[targetPresetIndex].unsaved = true
      })
    }
    handleClose() // Close drawer after import
  }

  if (!pickedFile) return triggerElement

  return (
    <SmallDrawer
      open={true}
      trigger={triggerElement}
      title="Import File"
      subtitle={
        parsedFile
          ? `Type: ${parsedFile.type}`
          : fileError
            ? "Error"
            : "Reading file..."
      }
      onOpenChange={(isOpen) => {
        if (!isOpen) handleClose()
      }}
    >
      {/* Error Display */}
      {!!fileError && <div className="mb-4 text-red-500">{fileError}</div>}

      {/* Content based on parsed file type */}
      {!!parsedFile && (
        <div className="flex flex-col gap-4">
          {/* Bank Import */}
          {parsedFile.type === "bank" && (
            <>
              <div>
                Importing bank: <b>{parsedFile.bank.name}</b>
              </div>
              <label className="text-sm font-medium">Target Bank Slot:</label>
              <Selection
                className="w-full"
                value={targetBankIndex.toString()}
                options={Object.fromEntries(
                  banks.map((b, i) => [
                    i.toString(),
                    `${numberToBankLetter[i]}`,
                  ]),
                )}
                onChange={(val) => {
                  setTargetBankIndex(parseInt(val))
                  setTargetPresetIndex(0) // Reset preset index when bank changes
                }}
              />
            </>
          )}

          {/* Preset Import */}
          {parsedFile.type === "preset" && (
            <>
              <div>
                Importing preset: <b>{parsedFile.preset.name}</b>
              </div>
              <label className="text-sm font-medium">Target Bank:</label>
              <Selection
                className="w-full"
                value={targetBankIndex.toString()}
                options={Object.fromEntries(
                  banks.map((b, i) => [
                    i.toString(),
                    `${numberToBankLetter[i]}`,
                  ]),
                )}
                onChange={(val) => {
                  setTargetBankIndex(parseInt(val))
                  setTargetPresetIndex(0) // Reset preset index when bank changes
                }}
              />
              <label className="text-sm font-medium">Target Preset Slot:</label>
              <Selection
                className="w-full"
                value={targetPresetIndex.toString()}
                // Generate options based on existing presets in the target bank
                options={Object.fromEntries(
                  banks[targetBankIndex]?.presets.map((preset, index) => [
                    index.toString(),
                    `Slot ${index + 1}: ${preset.name}`,
                  ]) || [],
                )}
                onChange={(val) => setTargetPresetIndex(parseInt(val))}
              />
            </>
          )}

          {/* Multiple Banks Import */}
          {parsedFile.type === "multipleBanks" && (
            <div>
              This will replace <b>all existing banks</b>.
            </div>
          )}

          {/* Action Buttons */}
          <div className="mt-4 flex flex-row gap-2">
            <Button variant="outline" onClick={handleClose}>
              Cancel
            </Button>
            <Button onClick={handleImport} disabled={!!fileError}>
              Import
            </Button>
          </div>
        </div>
      )}
    </SmallDrawer>
  )
}

export const Route = createFileRoute("/preset-manager/")({
  component: () => <PresetManager />,
})

export function PresetManager() {
  const navigate = Route.useNavigate()
  return (
    <div className="w-full">
      <div className="flex items-center justify-between">
        <div className="flex items-center space-x-4">
          <div className="flex flex-row space-x-1">
            <BankDropDown />
            <Separator orientation="vertical" className="mx-4 my-1 h-auto" />
            <Button variant="ghost" size="icon" onClick={selectPrevBank}>
              <ArrowLeft />
            </Button>
            <Button variant="ghost" size="icon" onClick={selectNextBank}>
              <ArrowRight />
            </Button>
            <Separator orientation="vertical" className="mx-4 my-1 h-auto" />
            <Button
              variant="ghost"
              size="icon"
              onClick={() => {
                const message = saveAllPresetsMessageFactory()
                sendWebSocketBuffer(message)
                usePresetManagerStore.setState((state) => {
                  state.banks.forEach((bank) => {
                    bank.presets.forEach((preset) => {
                      preset.unsaved = false
                    })
                  })
                })
              }}
              title="Save All Presets to Device"
            >
              <Save />
            </Button>
          </div>
          <Button
            variant="ghost"
            size="icon"
            onClick={() => {
              navigate({ to: "/preset/new" })
            }}
          >
            <Plus />
          </Button>

          <DownloadDrawer />

          <UploadDrawer />
        </div>
      </div>
      <PresetList />
    </div>
  )
}

function BankDropDown() {
  const banks = usePresetManagerStore((state) => state.banks)
  const selectedBankNumber = useAppStateStore((state) => state.selectedBank)
  return (
    <Selection
      className="w-16 rounded-lg py-1"
      value={selectedBankNumber.toString()}
      options={Object.fromEntries(
        banks.map((bank, index) => [
          index.toString(),
          numberToBankLetter[index],
        ]),
      )}
      onChange={(value) => {
        setSelectedBankNumber(parseInt(value))
      }}
    />
  )
}

export function PresetList() {
  const presets = useSelectedBank()?.presets
  const bankIndex = useAppStateStore((state) => state.selectedBank)

  if (!presets || presets.length === 0) {
    return <div>No presets</div>
  }
  return (
    <div className="flex w-full flex-col py-4">
      {presets.map((preset, index) => (
        // TODO: Fix key
        <PresetItem
          preset={preset}
          key={preset.name + index.toString()}
          index={index}
          bankIndex={bankIndex}
        />
      ))}
      <div className="mt-2 border-t pt-2 text-sm text-muted-foreground">
        {presets.length} presets in bank
      </div>
    </div>
  )
}

// Helper function to handle preset selection
function handlePresetSelect(
  bankIndex: number,
  presetIndex: number,
  preset: Preset,
  navigateToPreset?: () => void,
) {
  return async () => {
    const message = selectPresetAndBankMessageFactory(bankIndex, presetIndex)
    await sendWebSocketBuffer(message)
    setSelectedPresetNumber(presetIndex)
    setPreset(preset)
    if (navigateToPreset) {
      navigateToPreset()
    }
  }
}

function PresetItem({
  preset,
  index,
  bankIndex,
}: {
  preset: Preset
  index: number
  bankIndex: number
}) {
  const activeBank = useSelectedBankNumber()
  const activePreset = useSelectedPresetNumber()
  const isActive = activeBank === bankIndex && activePreset === index
  const navigate = Route.useNavigate()
  const handleSelect = handlePresetSelect(bankIndex, index, preset)
  const navigateToPreset = () => navigate({ to: "/preset" })

  return (
    <div
      className="group flex flex-col hover:cursor-pointer"
      onClick={async (e) => {
        // Prevent navigation if clicking on the menu
        if ((e.target as HTMLElement).closest(".preset-menu")) {
          return
        }
        handleSelect()
      }}
    >
      {/* <div
        className={cn(
          "w- m-auto flex w-full flex-row items-center rounded-sm p-1",
        )}
        style={{
          gap: `${preset.spacing * 0.01}rem`,
        }}
      >
        {preset?.segments.map((segment, i) => (
          <Dots
            baseSize={0.2}
            key={i}
            width={segment.width}
            selected={false}
            frontColor={segment.colorFront}
            backColor={segment.colorBack}
            frontOff={preset?.frontOff}
            showHit={false}
            className="p-0"
          />
        ))}
      </div> */}
      <div
        className={cn(
          "my-1 flex flex-row items-center justify-between rounded-xl border px-2 py-2 group-hover:bg-primary/50",
          isActive ? "bg-primary" : "",
        )}
      >
        <div className="flex items-center gap-2">
          <span>
            {preset.name}
            {preset.unsaved ? <span className="text-orange-500">*</span> : null}
          </span>
        </div>
        <div className="flex items-center gap-2">
          <Button
            variant="outline"
            size="icon"
            className="rounded-lg"
            onClick={(e) => {
              e.stopPropagation()
              handlePresetSelect(bankIndex, index, preset, navigateToPreset)()
            }}
          >
            <Eye className="h-4 w-4" />
          </Button>
          <PresetMenu index={index} />
        </div>
      </div>
    </div>
  )
}

function PresetMenu({ index }: { index: number }) {
  const preset = useSelectedBank()?.presets[index]
  const presetInCache = usePresetInCache()
  const currentBankIndex = useSelectedBankNumber()
  // const isBankFull = useSelectedBankIsFull()
  const [renameInput, setRenameInput] = useState(preset?.name)
  const [isDrawerOpen, setIsDrawerOpen] = useState(false)
  const [showDeleteConfirmation, setShowDeleteConfirmation] = useState(false)
  const [showRenameView, setShowRenameView] = useState(false)
  const navigate = Route.useNavigate()
  const handleAction = (action: () => void) => {
    action()
    setIsDrawerOpen(false)
  }
  const navigateToPreset = () => navigate({ to: "/preset" })

  const handleDelete = () => {
    deletePreset(index)
    setIsDrawerOpen(false)
  }

  const handlePaste = () => {
    pastePreset(index)
    setIsDrawerOpen(false)
  }

  const handleRename = () => {
    if (renameInput) {
      renamePreset(renameInput, index)
      setIsDrawerOpen(false)
    }
  }

  const renderMenuItems = () => {
    if (showDeleteConfirmation) {
      return (
        <>
          <div className="mb-4 text-sm text-muted-foreground">
            Are you sure you want to delete this preset? This action cannot be
            undone.
          </div>
          <div className="flex flex-row gap-2">
            <SmallDrawerButton
              key="back"
              onClick={() => setShowDeleteConfirmation(false)}
              Icon={ArrowLeft}
              variant="outline"
            >
              Back
            </SmallDrawerButton>
            <SmallDrawerButton
              key="confirm-delete"
              onClick={handleDelete}
              Icon={Trash2}
              variant="danger"
            >
              Delete
            </SmallDrawerButton>
          </div>
        </>
      )
    }

    if (showRenameView) {
      return (
        <>
          <Input
            value={renameInput}
            onChange={(e) => setRenameInput(e.target.value)}
            className="mb-4"
            autoFocus
            onKeyDown={(e) => {
              if (e.key === "Enter") {
                handleRename()
              }
            }}
          />
          <div className="flex flex-row gap-2">
            <SmallDrawerButton
              key="back"
              onClick={() => setShowRenameView(false)}
              Icon={ArrowLeft}
              variant="outline"
            >
              Back
            </SmallDrawerButton>
            <SmallDrawerButton
              key="confirm-rename"
              onClick={handleRename}
              Icon={Pencil}
            >
              Rename
            </SmallDrawerButton>
          </div>
        </>
      )
    }

    const items = [
      <SmallDrawerButton
        key="show"
        onClick={async () => {
          const selectPreset = handlePresetSelect(
            currentBankIndex,
            index,
            preset,
            navigateToPreset,
          )
          await selectPreset()
          setIsDrawerOpen(false)
        }}
        Icon={Eye}
      >
        Show Preset
      </SmallDrawerButton>,
      <SmallDrawerButton
        key="save"
        onClick={() =>
          handleAction(() => {
            const message = saveIndividualPresetMessageFactory(
              currentBankIndex,
              index,
            )
            sendWebSocketBuffer(message)
            updatePreset(currentBankIndex, index, {
              unsaved: false,
              transpose: 0,
            })
          })
        }
        Icon={Save}
      >
        Save Preset
      </SmallDrawerButton>,
      <SmallDrawerButton
        key="rename"
        onClick={() => setShowRenameView(true)}
        Icon={Pencil}
      >
        Rename
      </SmallDrawerButton>,
      <SmallDrawerButton
        key="copy"
        onClick={() => handleAction(() => copyPreset(index))}
        Icon={ClipboardCopy}
      >
        Copy
      </SmallDrawerButton>,

      <SmallDrawerButton
        key="init"
        onClick={() => handleAction(() => navigate({ to: "/preset/new" }))}
        Icon={ClipboardPaste}
        // disabled={!presetInCache}
      >
        Initialize
      </SmallDrawerButton>,

      <SmallDrawerButton
        key="download"
        onClick={() =>
          handleAction(() => exportPresetByIndex(currentBankIndex, index))
        }
        Icon={Download}
      >
        Download
      </SmallDrawerButton>,

      <SmallDrawerButton
        key="paste"
        onClick={() => handleAction(() => handlePaste())}
        Icon={ClipboardPaste}
        disabled={!presetInCache}
      >
        Paste
      </SmallDrawerButton>,
      // <SmallDrawerButton
      //   key="duplicate"
      //   onClick={() => handleAction(() => duplicatePreset(index))}
      //   Icon={Copy}
      //   disabled={isBankFull}
      // >
      //   Duplicate
      // </SmallDrawerButton>,
    ]

    // items.push(
    //   <SmallDrawerButton
    //     key="delete"
    //     variant="danger"
    //     onClick={() => setShowDeleteConfirmation(true)}
    //     Icon={Trash2}
    //   >
    //     Delete
    //   </SmallDrawerButton>,
    // )

    return items
  }

  return (
    <div
      className="preset-menu"
      onClick={(e) => {
        if ((e.target as HTMLElement).closest(".preset-menu")) {
          return
        }
        e.stopPropagation()
      }}
    >
      <SmallDrawer
        title={
          showDeleteConfirmation
            ? "Delete Preset"
            : showRenameView
              ? "Rename Preset"
              : "Preset Actions"
        }
        subtitle={
          showDeleteConfirmation || showRenameView
            ? ""
            : ` For ${preset?.name} `
        }
        trigger={
          <Button
            variant="outline"
            size="icon"
            type="button"
            className="rounded-lg"
          >
            <MoreVertical />
          </Button>
        }
        open={isDrawerOpen}
        onOpenChange={(open) => {
          setIsDrawerOpen(open)
          if (!open) {
            setShowDeleteConfirmation(false)
            setShowRenameView(false)
          }
        }}
      >
        {renderMenuItems()}
      </SmallDrawer>
    </div>
  )
}
