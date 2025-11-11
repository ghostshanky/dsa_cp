# DSA_CP - Spider Web Map Shortest Path Visualization

## Project Overview

This project demonstrates fundamental Data Structures and Algorithms (DSA) concepts through a practical spider web map visualization application. It implements two classic shortest path algorithms - Breadth-First Search (BFS) and Uniform Cost Search (UCS) - and provides an interactive web interface to visualize the results.

## What is This Project?

The DSA_CP project is an educational tool that visualizes how different pathfinding algorithms work on a graph structure. The project consists of:

1. **Backend**: A C++ application that implements graph algorithms
2. **Frontend**: A web-based visualization interface using Leaflet.js
3. **Data**: Sample graph data representing nodes and edges of a spider web-like map

The project simulates finding the shortest path between two points on a map, similar to how GPS navigation systems work, but using fundamental DSA algorithms.

## Why This Project?

This project serves several educational purposes:

- **Algorithm Visualization**: Makes abstract algorithms concrete through visual representation
- **Real-world Application**: Demonstrates how DSA concepts apply to real problems like navigation
- **Full-stack Development**: Combines backend C++ programming with frontend web development
- **Data Processing**: Shows how to read, process, and convert data between different formats (CSV, JSON)

## Project Structure

```
DSA_CP/
├── backend/                 # C++ backend implementation
│   ├── spider_web_map.cpp   # Main algorithm implementation
│   ├── sample_nodes.csv     # Sample node data (ID, lat, lon)
│   ├── sample_edges.csv     # Sample edge data (from, to, weight)
│   └── spider_web_map.exe   # Compiled executable
├── frontend/                # Web frontend
│   ├── index.html          # Main HTML page
│   ├── script.js           # JavaScript logic for visualization
│   ├── style.css           # CSS styling
│   ├── assets/             # Map images
│   └── data/               # Generated data files
│       ├── nodes.json      # Processed node data
│       ├── edges.json      # Processed edge data
│       ├── path.json       # Shortest path results
│       └── *_qgis.csv      # QGIS-compatible files
├── CMakeLists.txt          # CMake build configuration
└── README.md               # This file
```

## Code Explanation

### Backend (`backend/spider_web_map.cpp`)

#### Data Structures
```cpp
using AdjList = unordered_map<int, vector<pair<int,double>>>;
using NodeCoords = unordered_map<int, pair<double,double>>;
```

- **AdjList**: Adjacency list representation of the graph using hash map
  - Key: Node ID
  - Value: Vector of pairs (connected node ID, edge weight)
- **NodeCoords**: Hash map storing geographic coordinates for each node
  - Key: Node ID  
  - Value: Pair (latitude, longitude)

#### Core Algorithms

**1. Breadth-First Search (BFS)**
```cpp
pair<vector<int>, int> bfs_shortest_path(const AdjList &graph, int start, int goal)
```
- **Purpose**: Finds shortest path in unweighted graphs (minimum number of hops)
- **How it works**: Uses a queue to explore nodes level by level
- **Time Complexity**: O(V + E) where V = vertices, E = edges
- **Space Complexity**: O(V)

**2. Uniform Cost Search (UCS)**
```cpp
pair<vector<int>, double> ucs_shortest_path(const AdjList &graph, int start, int goal)
```
- **Purpose**: Finds shortest path in weighted graphs (minimum total distance)
- **How it works**: Uses priority queue to always expand the least costly path
- **Time Complexity**: O(E log V) with priority queue
- **Space Complexity**: O(V)

#### Key Functions

**Data Loading**:
- `read_nodes()`: Loads node coordinates from CSV file
- `read_edges()`: Loads graph edges and weights from CSV file

**Data Export**:
- `write_nodes_json()`: Converts nodes to JSON format for web frontend
- `write_edges_json()`: Converts edges to JSON format for web frontend
- `write_path_json()`: Exports algorithm results to JSON

**Utility Functions**:
- `create_directories_portable()`: Cross-platform directory creation
- `split_csv_line()`: Parses CSV lines with proper handling of quoted fields

### Frontend (`frontend/`)

#### HTML (`index.html`)
- Uses Leaflet.js for interactive map visualization
- Includes controls for data refresh and map centering
- Provides legend for different map elements

#### JavaScript (`script.js`)

**Map Initialization**:
```javascript
function initMapWithImage(extent, imageUrl) {
    // Creates map with geographic coordinates
    // Adds static QGIS export as basemap
    // Sets appropriate zoom constraints
}
```

**Data Loading**:
- Fetches JSON data from backend-generated files
- Converts data structures for efficient rendering
- Handles errors gracefully

**Visualization Functions**:
- `addNodeMarker()`: Renders nodes as interactive circle markers
- `addEdge()`: Draws edges as polylines between nodes
- `drawPath()`: Highlights the shortest path with different styling

#### CSS (`style.css`)
- Responsive design for different screen sizes
- Custom styling for map controls and UI elements
- Visual distinction between different graph elements

## How to Run

### Prerequisites
- C++ compiler (g++ 6.3.0 or later)
- Web browser (Chrome, Firefox, Safari, Edge)

### Build and Run

1. **Compile the backend**:
   ```bash
   cd backend
   g++ -std=c++14 -o spider_web_map spider_web_map.cpp
   ```

2. **Generate data files**:
   ```bash
   # Run BFS algorithm
   ./spider_web_map.exe sample_nodes.csv sample_edges.csv ../frontend/data 1 1 100
   
   # Run UCS algorithm  
   ./spider_web_map.exe sample_nodes.csv sample_edges.csv ../frontend/data 2 1 100
   ```

3. **Launch the frontend**:
   ```bash
   cd frontend
   # Open index.html in your web browser
   # On Windows: start index.html
   # On macOS: open index.html
   # On Linux: xdg-open index.html
   ```

### Command Line Arguments

The backend accepts the following arguments:
```bash
./spider_web_map.exe <nodes_file> <edges_file> <output_dir> [algorithm] [start_node] [goal_node]
```

- `nodes_file`: Path to CSV file containing node data
- `edges_file`: Path to CSV file containing edge data  
- `output_dir`: Directory to save JSON files
- `algorithm`: 1=BFS, 2=UCS (default: 1)
- `start_node`: Starting node ID (default: 1)
- `goal_node`: Goal node ID (default: 100)

## Sample Data

### Nodes Format (`sample_nodes.csv`)
```csv
id,lat,lon
1,12.970000,77.560000
2,12.971000,77.561000
3,12.972000,77.562000
...
```

### Edges Format (`sample_edges.csv`)
```csv
from,to,weight
1,2,150.5
2,3,120.3
3,4,200.7
...
```

## Algorithm Comparison

| Algorithm | Use Case | Time Complexity | Space Complexity | Optimality |
|-----------|----------|-----------------|------------------|------------|
| **BFS**   | Unweighted graphs | O(V + E) | O(V) | Optimal (minimum hops) |
| **UCS**   | Weighted graphs | O(E log V) | O(V) | Optimal (minimum cost) |

## Educational Value

This project demonstrates several important computer science concepts:

1. **Graph Theory**: Representation and traversal of graph structures
2. **Algorithm Design**: Implementation of classic pathfinding algorithms
3. **Data Structures**: Use of adjacency lists, priority queues, and hash maps
4. **File I/O**: Reading and writing different data formats (CSV, JSON)
5. **Web Development**: Client-server interaction and visualization
6. **Cross-platform Programming**: Portable code that works on different operating systems

## Future Enhancements

Potential improvements and extensions:

1. **Additional Algorithms**: Implement A*, Dijkstra's algorithm, or Bellman-Ford
2. **Interactive Interface**: Allow users to select start/end points graphically
3. **Real Data**: Integrate with real map APIs (OpenStreetMap, Google Maps)
4. **Performance Analysis**: Add timing and memory usage comparisons
5. **Multiple Algorithms**: Run and compare multiple algorithms simultaneously
6. **Dynamic Updates**: Support real-time graph modifications

## Contributing

This project is designed for educational purposes. Feel free to:
- Modify algorithms for different use cases
- Add new visualization features
- Improve the user interface
- Add more sample datasets
- Enhance error handling and validation

## License

This project is open source and available for educational and learning purposes.