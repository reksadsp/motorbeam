import { X } from "lucide-react"
import { Drawer } from "vaul"

interface SheetProps {
  trigger: React.ReactNode
  children: React.ReactNode
}

export default function Sheet({ trigger, children }: SheetProps) {
  return (
    <Drawer.Root>
      <Drawer.Trigger>{trigger}</Drawer.Trigger>
      <Drawer.Portal>
        <Drawer.Overlay className="fixed inset-0 z-50 bg-black/15 backdrop-blur-[3px] dark:bg-black/15" />
        <Drawer.Content className="fixed bottom-0 z-[9999] max-h-[60vh] w-full overflow-hidden rounded-t-2xl bg-background outline-none">
          <Drawer.Close asChild>
            <button
              type="button"
              data-vaul-no-drag=""
              className="absolute right-4 top-4"
            >
              <X className="h-4 w-4" />
            </button>
          </Drawer.Close>

          <div className="flex flex-col overflow-y-auto p-3">
            <header className="mb-4 flex h-12 flex-row items-center justify-between border-b">
              <h2 className="text-lg font-semibold md:font-medium">
                Advanced Settings
              </h2>
            </header>

            <div className="flex flex-col gap-4">{children}</div>
          </div>
        </Drawer.Content>
      </Drawer.Portal>
    </Drawer.Root>
  )
}
