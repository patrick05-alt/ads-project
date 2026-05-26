# Datar DBMS: Multi-Structure Visualizer

Datar DBMS is a custom-built, full-stack database visualization and management tool. It dynamically indexes data using advanced tree structures and visually demonstrates the internal mechanisms of database operations (insertion, deletion, searching, range queries) in real-time.

## 🏗 System Architecture

The application is split into three main decoupled layers:

1. **Core Engine (C++)**: A high-performance database engine built from scratch. It implements Red-Black Trees, B-Trees, Binary Search Trees, and Binomial Heaps. It communicates asynchronously via standard I/O.
2. **API Middleware (Node.js/Express)**: Acts as the bridge. It spawns the C++ engine, initializes it with data from `data.json`, handles REST endpoints, and broadcasts execution steps in real-time via WebSockets.
3. **Admin Panel (React/Vite)**: A dynamic, interactive frontend built with React Flow. It listens to the WebSocket stream to animate algorithms step-by-step and auto-adjusts the viewport to track traversals.

## 🌳 Implemented Data Structures

The application automatically parses numeric fields (e.g., `id`, `age`, `salary`, `score`) and creates four distinct indices for each:
- **Red-Black Tree**: Demonstrates self-balancing properties, color flipping, and rotations.
- **B-Tree**: Simulates database disk paging, containing multiple keys per node. Highly optimized for range queries.
- **Binary Search Tree (BST)**: A baseline unbalanced tree structure to contrast against self-balancing trees.
- **Binomial Heap**: Included to demonstrate priority-queue algorithms and restructuring properties.

## 🚀 How to Run the Application

### 1. Compile the Core Engine
Ensure you have `g++` installed. Open your terminal and build the C++ executable:
```bash
cd core-engine
build.bat
```
*(This generates `engine.exe` inside the `core-engine` directory).*

### 2. Start the API Server
Open a new terminal session, install dependencies, and launch the Node.js middleware:
```bash
cd api-layer
npm install
node server.js
```
*(This runs on `http://localhost:3001` and connects to the C++ engine).*

### 3. Start the Admin Panel
Open a final terminal session, install the frontend dependencies, and start the development server:
```bash
cd admin-panel
npm install
npm run dev
```
*(Access the web interface at `http://localhost:5173/` or the port given in your terminal).*

## ✨ Features
- **Live Algorithm Playback**: Watch the search and insert operations traverse the tree node-by-node.
- **Playback Controls**: Pause, play, and adjust animation speed.
- **Auto-Zoom Reset**: Smoothly resets the viewport to frame the full tree once an operation completes.
- **Hover Interactions**: Instantly view the full database record of any node by hovering over it.

## 📄 Documentation
For a comprehensive overview of the architecture and algorithm theory, compile or view the provided `documentation.tex` file in the project root.
