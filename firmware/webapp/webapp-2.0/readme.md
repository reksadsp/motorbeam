# Drumbeam Webapp 2.0

A modern React-based web application for Drumbeam, built with TypeScript and Vite.

- [Drumbeam Webapp 2.0](#drumbeam-webapp-20)
  - [Project Structure](#project-structure)
  - [Tech Stack](#tech-stack)
  - [Getting Started](#getting-started)
    - [Prerequisites](#prerequisites)
    - [Installation](#installation)
    - [Development](#development)
    - [Available Scripts](#available-scripts)
  - [Code Overview](#code-overview)

## Project Structure

```****
webapp-2.0/
├── src/                    # Source code
│   ├── components/        # Reusable UI components
│   ├── hooks/            # Custom React hooks
│   ├── lib/              # Utility libraries and shared code
│   ├── models/           # Data models and types
│   ├── routes/           # Application routes and pages
│   ├── stores/           # State management (Zustand stores)
│   ├── types/            # TypeScript type definitions
│   ├── helpers/          # Helper functions and utilities
├── public/               # Static assets (for example images for the documentation)
└── dist/                # Production build output
```

## Tech Stack

- **Framework**: React 18 with TypeScript
- **Build Tool**: Vite
- **Styling**: Tailwind CSS
- **State Management**: Zustand
- **Routing**: TanStack Router
- **Development Tools**:
  - ESLint for code linting
  - TypeScript for type checking
  - Prettier for code formatting

## Getting Started

### Prerequisites

- Node.js (LTS version recommended)
- npm or bun package manager

### Installation

2. Install dependencies:
   ```bash
   bun install
   ```

### Development

Start the development server:

```bash
bun dev
```

The application will be available at [http://localhost:3001](http://localhost:3001)

### Available Scripts

- `bun run dev` - Start development server
- `bun run build` - Build for production
- `bun run serve` - Preview production build
- `bun run lint` - Run ESLint

## Code Overview

This will give a short overview of the architecture of the app.
First its important to get familiar with `tanstack router` it uses file bases routing. So every file in the the [route](./src/routes/) folder will be available via the urls. [here](https://tanstack.com/router/latest/docs/framework/react/routing/file-based-routing) is a good start to it. But basicall the page [routes/about.tsx](./src/routes/about.tsx) will be available under the domain `https://localhost:3001/about`.
Also there are Layouts. Layouts can **wrap** routes.

An important file is the [\_\_root.tsx](./src/routes/__root.tsx) it wraps every page. In of the app. Here we also handel things that should be "don only once".

For example connect to the websocket. Or handel incoming messages. The function `handleBinaryMessage` handle incoming flatbuffer mesages. There is again a multiple function to simplify the use of flatbuffers. They are in [flatbuffer.helpers.ts](./src/helpers/flatbuffer.helpers.ts).

One more important concept are the [stores](./src/stores/) they handle state that is shared between multiple components. They hold the state and also provide functions to mutate the state. The files may look big but there are often just simple functions like get and set to change the state.

The state works internal wit [models](./src/models/) which are the objects. They mostly look like the flatbuffers but are simpler to work with.
