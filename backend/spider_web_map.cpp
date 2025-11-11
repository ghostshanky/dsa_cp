// Filename: spider_web_map.cpp
// Backend for "Shortest Path in a Spider Web Map"
// C++17, only uses STL and POSIX/Windows mkdir (no <filesystem>)

#include <bits/stdc++.h>
#if defined(_WIN32)
  #include <direct.h>    // _mkdir
  #include <sys/stat.h>
#else
  #include <sys/types.h>
  #include <sys/stat.h>  // mkdir, stat
  #include <unistd.h>
#endif

using namespace std;

using AdjList = unordered_map<int, vector<pair<int,double>>>;
using NodeCoords = unordered_map<int, pair<double,double>>;

// ---------- Utility ----------
static inline string trim(const string &s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

vector<string> split_csv_line(const string &line) {
    vector<string> parts;
    string cur;
    for (char c : line) {
        if (c == ',') {
            parts.push_back(trim(cur));
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    parts.push_back(trim(cur));
    return parts;
}

// ---------- small portable create_directories (recursive) ----------
bool path_exists_and_is_dir(const string &path) {
    struct stat st;
    if (stat(path.c_str(), &st) != 0) return false;
#if defined(_WIN32)
    return (st.st_mode & _S_IFDIR) != 0;
#else
    return S_ISDIR(st.st_mode);
#endif
}

int platform_mkdir(const char *path) {
#if defined(_WIN32)
    return _mkdir(path); // returns 0 on success, -1 on error
#else
    return mkdir(path, 0755); // returns 0 on success, -1 on error
#endif
}

// Create directories recursively (like mkdir -p)
// Accepts both forward '/' and backslash separators; will use '/' as splitter.
bool create_directories_portable(const string &dir) {
    if (dir.empty()) return false;
    if (path_exists_and_is_dir(dir)) return true;

    string accum;
    // If path starts with a drive letter (Windows) or slash, preserve it
    size_t i = 0;
#if defined(_WIN32)
    // handle "C:\..." or "C:/" prefixes
    if (dir.size() >= 2 && isalpha(dir[0]) && dir[1] == ':') {
        accum = dir.substr(0, 2); // "C:"
        i = 2;
    }
    // Also allow UNC paths \\server\share (skip initial \\)
    if (dir.size() >= 2 && dir[0] == '\\' && dir[1] == '\\') {
        // fallback: just start from beginning; _mkdir will handle it
        accum = "";
        i = 0;
    }
#else
    if (dir[0] == '/') {
        accum = "/";
        i = 1;
    }
#endif

    // iterate components separated by '/' or '\'
    for (; i < dir.size(); ++i) {
        char c = dir[i];
        if (c == '/' || c == '\\') {
            if (!accum.empty() && !path_exists_and_is_dir(accum)) {
                if (platform_mkdir(accum.c_str()) != 0) {
                    // maybe it was created concurrently or permission issue
                    if (!path_exists_and_is_dir(accum)) return false;
                }
            }
            accum.push_back('/'); // normalize to '/'
        } else {
            accum.push_back(c);
        }
    }
    // final component
    if (!accum.empty() && !path_exists_and_is_dir(accum)) {
        if (platform_mkdir(accum.c_str()) != 0) {
            if (!path_exists_and_is_dir(accum)) return false;
        }
    }
    return true;
}

// join path components (simple)
string join_path(const string &a, const string &b) {
    if (a.empty()) return b;
    char last = a.back();
    if (last == '/' || last == '\\') return a + b;
    return a + "/" + b;
}

// ---------- File readers ----------
bool read_nodes(const string &filename, NodeCoords &nodes) {
    ifstream fin(filename);
    if (!fin.is_open()) {
        cerr << "Error: could not open nodes file '" << filename << "'\n";
        return false;
    }
    string line;
    while (getline(fin, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        auto parts = split_csv_line(line);
        if (parts.size() < 3) continue;
        try {
            int id = stoi(parts[0]);
            double lat = stod(parts[1]);
            double lon = stod(parts[2]);
            nodes[id] = {lat, lon};
        } catch (...) {
            continue;
        }
    }
    fin.close();
    return true;
}

bool read_edges(const string &filename, AdjList &graph) {
    ifstream fin(filename);
    if (!fin.is_open()) {
        cerr << "Error: could not open edges file '" << filename << "'\n";
        return false;
    }
    string line;
    while (getline(fin, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        auto parts = split_csv_line(line);
        if (parts.size() < 3) continue;
        try {
            int u = stoi(parts[0]);
            int v = stoi(parts[1]);
            double w = stod(parts[2]);
            graph[u].push_back({v, w});
            graph[v].push_back({u, w});
        } catch (...) {
            continue;
        }
    }
    fin.close();
    return true;
}

// ---------- BFS ----------
pair<vector<int>, int> bfs_shortest_path(const AdjList &graph, int start, int goal) {
    vector<int> path;
    if (start == goal) {
        path.push_back(start);
        return {path, 0};
    }

    unordered_map<int, bool> visited;
    unordered_map<int, int> parent;
    queue<int> q;

    visited[start] = true;
    q.push(start);

    bool found = false;
    while (!q.empty()) {
        int u = q.front(); q.pop();
        auto it = graph.find(u);
        if (it == graph.end()) continue;
        for (const auto &p : it->second) {
            int v = p.first;
            if (!visited[v]) {
                visited[v] = true;
                parent[v] = u;
                if (v == goal) { found = true; break; }
                q.push(v);
            }
        }
        if (found) break;
    }

    if (!found) return {vector<int>{}, -1};

    int cur = goal;
    while (cur != start) {
        path.push_back(cur);
        cur = parent[cur];
    }
    path.push_back(start);
    reverse(path.begin(), path.end());
    int hops = static_cast<int>(path.size()) - 1;
    return {path, hops};
}

// ---------- UCS (Dijkstra-style, stops when goal popped) ----------
pair<vector<int>, double> ucs_shortest_path(const AdjList &graph, int start, int goal) {
    vector<int> path;
    if (start == goal) {
        path.push_back(start);
        return {path, 0.0};
    }

    using PQItem = pair<double,int>;
    priority_queue<PQItem, vector<PQItem>, greater<PQItem>> pq;
    unordered_map<int, double> dist;
    unordered_map<int, int> parent;
    unordered_map<int, bool> visited;

    dist[start] = 0.0;
    pq.push({0.0, start});

    while (!pq.empty()) {
        auto item = pq.top(); pq.pop();
        double d = item.first;
        int u = item.second;
        if (visited[u]) continue;
        visited[u] = true;

        if (u == goal) break;

        auto it = graph.find(u);
        if (it == graph.end()) continue;
        for (const auto &edge : it->second) {
            int v = edge.first;
            double w = edge.second;
            double nd = d + w;
            if (!dist.count(v) || nd < dist[v]) {
                dist[v] = nd;
                parent[v] = u;
                pq.push({nd, v});
            }
        }
    }

    if (!dist.count(goal)) return {vector<int>{}, -1.0};

    int cur = goal;
    while (cur != start) {
        path.push_back(cur);
        cur = parent[cur];
    }
    path.push_back(start);
    reverse(path.begin(), path.end());
    return {path, dist[goal]};
}

// ---------- JSON writers (manual formatting, using portable create_directories_portable) ----------
bool write_nodes_json(const string &outdir, const NodeCoords &nodes) {
    if (!create_directories_portable(outdir)) return false;
    string fname = join_path(outdir, "nodes.json");
    ofstream fout(fname);
    if (!fout.is_open()) return false;

    fout << "[\n";
    bool first = true;
    for (auto &kv : nodes) {
        if (!first) fout << ",\n";
        fout << "  { \"id\": " << kv.first
             << ", \"lat\": " << fixed << setprecision(6) << kv.second.first
             << ", \"lon\": " << fixed << setprecision(6) << kv.second.second
             << " }";
        first = false;
    }
    fout << "\n]\n";
    fout.close();
    return true;
}

bool write_edges_json(const string &outdir, const AdjList &graph) {
    if (!create_directories_portable(outdir)) return false;
    string fname = join_path(outdir, "edges.json");
    ofstream fout(fname);
    if (!fout.is_open()) return false;

    set<pair<int,int>> seen;
    fout << "[\n";
    bool first = true;
    for (const auto &kv : graph) {
        int u = kv.first;
        for (const auto &p : kv.second) {
            int v = p.first;
            double w = p.second;
            int a = min(u,v), b = max(u,v);
            if (seen.insert({a,b}).second) {
                if (!first) fout << ",\n";
                fout << "  { \"u\": " << a << ", \"v\": " << b
                     << ", \"weight\": " << fixed << setprecision(3) << w << " }";
                first = false;
            }
        }
    }
    fout << "\n]\n";
    fout.close();
    return true;
}

bool write_path_json(const string &outdir,
                     const string &algorithm,
                     int start, int goal,
                     const vector<int> &path,
                     double total_distance,
                     int hops,
                     bool found) {
    if (!create_directories_portable(outdir)) return false;
    string fname = join_path(outdir, "path.json");
    ofstream fout(fname);
    if (!fout.is_open()) return false;

    fout << "{\n";
    fout << "  \"algorithm\": \"" << algorithm << "\",\n";
    fout << "  \"start\": " << start << ",\n";
    fout << "  \"goal\": " << goal << ",\n";
    fout << "  \"found\": " << (found ? "true" : "false") << ",\n";

    fout << "  \"path\": [";
    for (size_t i = 0; i < path.size(); ++i) {
        if (i) fout << ", ";
        fout << path[i];
    }
    fout << "],\n";

    if (algorithm == "UCS") {
        if (found)
            fout << "  \"total_distance\": " << fixed << setprecision(3) << total_distance << "\n";
        else
            fout << "  \"total_distance\": null\n";
    } else if (algorithm == "BFS") {
        if (found)
            fout << "  \"hops\": " << hops << "\n";
        else
            fout << "  \"hops\": null\n";
    } else {
        fout << "  \"info\": null\n";
    }

    fout << "}\n";
    fout.close();
    return true;
}

// ---------- Helper to print path ----------
void print_path_console(const vector<int> &path) {
    for (size_t i = 0; i < path.size(); ++i) {
        cout << path[i];
        if (i + 1 < path.size()) cout << " -> ";
    }
    cout << "\n";
}

// ---------- Main ----------
int main(int argc, char** argv) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    string nodes_file = "sample_nodes.csv";
    string edges_file = "sample_edges.csv";
    string out_dir    = "../frontend/data";
    int choice = 1;
    int start = 1;
    int goal = 100;

    if (argc >= 2) nodes_file = argv[1];
    if (argc >= 3) edges_file = argv[2];
    if (argc >= 4) out_dir    = argv[3];
    if (argc >= 5) choice     = stoi(argv[4]);
    if (argc >= 6) start      = stoi(argv[5]);
    if (argc >= 7) goal       = stoi(argv[6]);

    cout << "=== Spider Web Map Backend ===\n";
    cout << "Nodes file: " << nodes_file << "\n";
    cout << "Edges file: " << edges_file << "\n";
    cout << "Output directory: " << out_dir << "\n\n";

    NodeCoords nodes;
    AdjList graph;

    // --- Load data ---
    if (!read_nodes(nodes_file, nodes)) {
        cerr << "Failed to read nodes. Exiting.\n";
        return 1;
    }
    if (!read_edges(edges_file, graph)) {
        cerr << "Failed to read edges. Exiting.\n";
        return 1;
    }

    // --- Write base JSONs ---
    if (write_nodes_json(out_dir, nodes))
        cout << "Wrote nodes.json (" << nodes.size() << " nodes)\n";
    else
        cerr << "Failed to write nodes.json\n";

    if (write_edges_json(out_dir, graph)) {
        size_t edge_est = 0;
        for (auto &kv : graph) edge_est += kv.second.size();
        cout << "Wrote edges.json (~" << edge_est/2 << " edges)\n";
    } else {
        cerr << "Failed to write edges.json\n";
    }

    // --- Use command line arguments or show usage ---
    if (argc < 4) {
        cout << "Usage: " << argv[0] << " <nodes_file> <edges_file> <output_dir> [algorithm] [start_node] [goal_node]\n";
        cout << "  algorithm: 1=BFS, 2=UCS (default: 1)\n";
        cout << "  start_node: starting node ID (default: 1)\n";
        cout << "  goal_node: goal node ID (default: 100)\n";
        cout << "\nChoose algorithm:\n";
        cout << "1. BFS (unweighted: min hops)\n";
        cout << "2. UCS (weighted: min distance)\n";
        cout << "Enter choice (1 or 2): " << flush;

        if (!(cin >> choice)) {
            cerr << "Invalid input. Exiting.\n";
            return 1;
        }

        cout << "Enter start node id: " << flush;
        if (!(cin >> start)) {
            cerr << "Invalid start node. Exiting.\n";
            return 1;
        }

        cout << "Enter goal node id: " << flush;
        if (!(cin >> goal)) {
            cerr << "Invalid goal node. Exiting.\n";
            return 1;
        }
    }

    if (!nodes.count(start)) {
        cerr << "Start node not in dataset. Exiting.\n";
        return 1;
    }
    if (!nodes.count(goal)) {
        cerr << "Goal node not in dataset. Exiting.\n";
        return 1;
    }

    cout << "\n";

    // --- Run selected algorithm ---
    vector<int> path;
    bool found = false;
    double total_distance = -1.0;
    int hops = -1;

    if (choice == 1) {
        cout << "Running BFS (min hops)...\n";
        auto res = bfs_shortest_path(graph, start, goal);
        path = res.first;
        hops = res.second;
        found = !path.empty();
        if (found) {
            cout << "Path found (BFS): ";
            print_path_console(path);
            cout << "Total hops: " << hops << "\n";
        } else {
            cout << "No path found.\n";
        }
        if (write_path_json(out_dir, "BFS", start, goal, path, -1.0, hops, found))
            cout << "Wrote path.json\n";
        else
            cerr << "Failed to write path.json\n";
    }
    else if (choice == 2) {
        cout << "Running UCS (min distance)...\n";
        auto res = ucs_shortest_path(graph, start, goal);
        path = res.first;
        total_distance = res.second;
        found = !path.empty();
        if (found) {
            cout << "Path found (UCS): ";
            print_path_console(path);
            cout << fixed << setprecision(3);
            cout << "Total distance: " << total_distance << " meters\n";
        } else {
            cout << "No path found.\n";
        }
        if (write_path_json(out_dir, "UCS", start, goal, path, total_distance, -1, found))
            cout << "Wrote path.json\n";
        else
            cerr << "Failed to write path.json\n";
    }
    else {
        cerr << "Invalid choice. Exiting.\n";
        return 1;
    }

    // ======================================================
    // ----- EXTRA: Export QGIS-compatible CSVs -----
    // ======================================================
    {
        string out_qgis_nodes = join_path(out_dir, "nodes_qgis.csv");
        ofstream fn(out_qgis_nodes);
        fn << "id,lat,lon\n";
        for (auto &n : nodes) {
            fn << n.first << "," << n.second.first << "," << n.second.second << "\n";
        }
        fn.close();

        string out_qgis_edges = join_path(out_dir, "edges_qgis.csv");
        ofstream fe(out_qgis_edges);
        fe << "u,v,weight,lat1,lon1,lat2,lon2\n";
        set<pair<int,int>> seen;
        for (auto &kv : graph) {
            int u = kv.first;
            for (auto &p : kv.second) {
                int v = p.first;
                if (u < v && seen.insert({u,v}).second) {
                    fe << u << "," << v << "," << p.second << ","
                       << nodes[u].first << "," << nodes[u].second << ","
                       << nodes[v].first << "," << nodes[v].second << "\n";
                }
            }
        }
        fe.close();

        if (found && !path.empty()) {
            string out_qgis_path = join_path(out_dir, "path_qgis.csv");
            ofstream fp(out_qgis_path);
            fp << "order,id,lat,lon\n";
            for (size_t i = 0; i < path.size(); ++i) {
                int id = path[i];
                fp << i + 1 << "," << id << ","
                   << nodes[id].first << "," << nodes[id].second << "\n";
            }
            fp.close();
        }

        cout << "QGIS CSVs exported to " << out_dir << "\n";
    }
    // ======================================================

    cout << "\nDone. All outputs in: " << out_dir << "\n";
    return 0;
}
