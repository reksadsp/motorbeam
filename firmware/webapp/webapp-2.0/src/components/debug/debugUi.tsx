import { create } from "zustand"

// Define the debug state interface
interface DebugState {
  isOpen: boolean
  logs: string[]
  toggleDebug: () => void
  addLog: (log: string) => void
  clearLogs: () => void
}

// Create the debug store
const useDebugStore = create<DebugState>((set) => ({
  isOpen: false,
  logs: [],
  toggleDebug: () => set((state) => ({ isOpen: !state.isOpen })),
  addLog: (log) => set((state) => ({ logs: [...state.logs, log] })),
  clearLogs: () => set({ logs: [] }),
}))

export function DebugUI() {
  const { isOpen, logs, toggleDebug, clearLogs } = useDebugStore(
    (state: DebugState) => ({
      isOpen: state.isOpen,
      logs: state.logs,
      toggleDebug: state.toggleDebug,
      clearLogs: state.clearLogs,
    }),
  )

  if (!isOpen) {
    return (
      <button type="button" onClick={toggleDebug}>
        Show Debug
      </button>
    )
  }

  return (
    <div>
      <div>
        <h3>Debug Panel</h3>
        <div>
          <button type="button" onClick={clearLogs}>
            Clear
          </button>
          <button type="button" onClick={toggleDebug}>
            Close
          </button>
        </div>
      </div>
      <div>
        {logs.length === 0 ? (
          <p>No logs yet</p>
        ) : (
          <ul>
            {logs.map((log: string, index: number) => (
              <li key={index}>{log}</li>
            ))}
          </ul>
        )}
      </div>
    </div>
  )
}

// Export the store for external use
export const useDebug = useDebugStore
