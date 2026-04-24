#include <iostream>
#include <vector>
#include <queue>
#include <stack>
#include <map>
#include <set>
#include <string>
#include <sstream>
#include <algorithm>
#include <climits>
#include <cmath>
#include <numeric>

using namespace std;

// ─── Constants ────────────────────────────────────────────────────
const int INF = 1e9;

// ─── Graph Representation ─────────────────────────────────────────
// Passed via stdin as adjacency list
// Format:
//   N M        (nodes, edges)
//   node_names (N space-separated)
//   u v w      (M edges: from-index, to-index, weight)  [0-indexed]

struct Edge {
    int u, v, w;
};

struct Graph {
    int N, M;
    vector<string> names;
    vector<vector<pair<int,int>>> adj;  // adj[u] = {v, w}
    vector<Edge> edges;
};

Graph readGraph() {
    Graph G;
    cin >> G.N >> G.M;
    G.names.resize(G.N);
    G.adj.resize(G.N);
    for (int i = 0; i < G.N; i++) cin >> G.names[i];
    for (int i = 0; i < G.M; i++) {
        int u, v, w; cin >> u >> v >> w;
        G.adj[u].push_back({v, w});
        G.adj[v].push_back({u, w});
        G.edges.push_back({u, v, w});
    }
    return G;
}

// ─── Output Helpers ───────────────────────────────────────────────
string joinInts(const vector<int>& v, const string& sep) {
    ostringstream oss;
    for (int i = 0; i < (int)v.size(); i++) {
        if (i) oss << sep;
        oss << v[i];
    }
    return oss.str();
}

// ─── 1. Dijkstra ──────────────────────────────────────────────────
void dijkstra(const Graph& G, int src, int dst) {
    vector<int> dist(G.N, INF), prev(G.N, -1);
    priority_queue<pair<int,int>, vector<pair<int,int>>, greater<>> pq;
    dist[src] = 0;
    pq.push({0, src});

    while (!pq.empty()) {
        auto [d, u] = pq.top(); pq.pop();
        if (d > dist[u]) continue;
        for (auto [v, w] : G.adj[u]) {
            if (dist[u] + w < dist[v]) {
                dist[v] = dist[u] + w;
                prev[v] = u;
                pq.push({dist[v], v});
            }
        }
    }

    // Reconstruct path
    vector<int> path;
    if (dist[dst] < INF) {
        for (int x = dst; x != -1; x = prev[x]) path.push_back(x);
        reverse(path.begin(), path.end());
    }

    cout << "ALGORITHM:Dijkstra\n";
    cout << "SRC:" << src << "\n";
    cout << "DST:" << dst << "\n";
    cout << "DIST:" << (dist[dst] == INF ? -1 : dist[dst]) << "\n";
    cout << "PATH:" << joinInts(path, ",") << "\n";

    // All distances from src
    cout << "ALL_DISTS:";
    for (int i = 0; i < G.N; i++) {
        if (i) cout << ",";
        cout << (dist[i] == INF ? -1 : dist[i]);
    }
    cout << "\n";
}

// ─── 2. Bellman-Ford ──────────────────────────────────────────────
void bellmanFord(const Graph& G, int src, int dst) {
    vector<int> dist(G.N, INF), prev(G.N, -1);
    dist[src] = 0;

    // Relax N-1 times
    for (int iter = 0; iter < G.N - 1; iter++) {
        bool updated = false;
        for (auto& e : G.edges) {
            // forward
            if (dist[e.u] != INF && dist[e.u] + e.w < dist[e.v]) {
                dist[e.v] = dist[e.u] + e.w;
                prev[e.v] = e.u;
                updated = true;
            }
            // backward (undirected)
            if (dist[e.v] != INF && dist[e.v] + e.w < dist[e.u]) {
                dist[e.u] = dist[e.v] + e.w;
                prev[e.u] = e.v;
                updated = true;
            }
        }
        if (!updated) break;
    }

    // Check negative cycle
    bool neg_cycle = false;
    for (auto& e : G.edges) {
        if (dist[e.u] != INF && dist[e.u] + e.w < dist[e.v]) { neg_cycle = true; break; }
        if (dist[e.v] != INF && dist[e.v] + e.w < dist[e.u]) { neg_cycle = true; break; }
    }

    vector<int> path;
    if (!neg_cycle && dist[dst] < INF) {
        for (int x = dst; x != -1; x = prev[x]) path.push_back(x);
        reverse(path.begin(), path.end());
    }

    cout << "ALGORITHM:Bellman-Ford\n";
    cout << "SRC:" << src << "\n";
    cout << "DST:" << dst << "\n";
    cout << "DIST:" << (dist[dst] == INF ? -1 : dist[dst]) << "\n";
    cout << "PATH:" << joinInts(path, ",") << "\n";
    cout << "NEG_CYCLE:" << (neg_cycle ? "yes" : "no") << "\n";

    cout << "ALL_DISTS:";
    for (int i = 0; i < G.N; i++) {
        if (i) cout << ",";
        cout << (dist[i] == INF ? -1 : dist[i]);
    }
    cout << "\n";
}

// ─── 3. Floyd-Warshall ────────────────────────────────────────────
void floydWarshall(const Graph& G) {
    int N = G.N;
    vector<vector<int>> dist(N, vector<int>(N, INF));
    vector<vector<int>> next(N, vector<int>(N, -1));

    for (int i = 0; i < N; i++) dist[i][i] = 0;
    for (auto& e : G.edges) {
        if (e.w < dist[e.u][e.v]) {
            dist[e.u][e.v] = e.w;
            dist[e.v][e.u] = e.w;
            next[e.u][e.v] = e.v;
            next[e.v][e.u] = e.u;
        }
    }

    for (int k = 0; k < N; k++)
        for (int i = 0; i < N; i++)
            for (int j = 0; j < N; j++)
                if (dist[i][k] != INF && dist[k][j] != INF &&
                    dist[i][k] + dist[k][j] < dist[i][j]) {
                    dist[i][j] = dist[i][k] + dist[k][j];
                    next[i][j] = next[i][k];
                }

    cout << "ALGORITHM:Floyd-Warshall\n";
    cout << "N:" << N << "\n";
    // Output flat matrix
    cout << "MATRIX:";
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) {
            if (i || j) cout << ",";
            cout << (dist[i][j] == INF ? -1 : dist[i][j]);
        }
    cout << "\n";
}

// ─── 4. BFS ───────────────────────────────────────────────────────
void bfs(const Graph& G, int src) {
    vector<int> visited(G.N, 0), level(G.N, -1), prev(G.N, -1);
    queue<int> q;
    q.push(src); visited[src] = 1; level[src] = 0;
    vector<int> order;

    while (!q.empty()) {
        int u = q.front(); q.pop();
        order.push_back(u);
        for (auto [v, w] : G.adj[u]) {
            if (!visited[v]) {
                visited[v] = 1;
                level[v] = level[u] + 1;
                prev[v] = u;
                q.push(v);
            }
        }
    }

    cout << "ALGORITHM:BFS\n";
    cout << "SRC:" << src << "\n";
    cout << "ORDER:" << joinInts(order, ",") << "\n";
    cout << "LEVELS:";
    for (int i = 0; i < G.N; i++) { if (i) cout << ","; cout << level[i]; }
    cout << "\n";
    cout << "PREV:";
    for (int i = 0; i < G.N; i++) { if (i) cout << ","; cout << prev[i]; }
    cout << "\n";
}

// ─── 5. DFS ───────────────────────────────────────────────────────
void dfsUtil(const Graph& G, int u, vector<int>& visited,
             vector<int>& order, vector<int>& prev) {
    visited[u] = 1;
    order.push_back(u);
    for (auto [v, w] : G.adj[u]) {
        if (!visited[v]) {
            prev[v] = u;
            dfsUtil(G, v, visited, order, prev);
        }
    }
}

void dfs(const Graph& G, int src) {
    vector<int> visited(G.N, 0), order, prev(G.N, -1);
    dfsUtil(G, src, visited, order, prev);

    cout << "ALGORITHM:DFS\n";
    cout << "SRC:" << src << "\n";
    cout << "ORDER:" << joinInts(order, ",") << "\n";
    cout << "PREV:";
    for (int i = 0; i < G.N; i++) { if (i) cout << ","; cout << prev[i]; }
    cout << "\n";
}

// ─── 6. Kruskal MST ───────────────────────────────────────────────
struct DSU {
    vector<int> p, rank_;
    DSU(int n) : p(n), rank_(n, 0) { iota(p.begin(), p.end(), 0); }
    int find(int x) { return p[x] == x ? x : p[x] = find(p[x]); }
    bool unite(int a, int b) {
        a = find(a); b = find(b);
        if (a == b) return false;
        if (rank_[a] < rank_[b]) swap(a, b);
        p[b] = a;
        if (rank_[a] == rank_[b]) rank_[a]++;
        return true;
    }
};

void kruskal(const Graph& G) {
    vector<Edge> sorted_edges = G.edges;
    sort(sorted_edges.begin(), sorted_edges.end(),
         [](const Edge& a, const Edge& b){ return a.w < b.w; });

    DSU dsu(G.N);
    vector<Edge> mst;
    int total = 0;

    for (auto& e : sorted_edges) {
        if (dsu.unite(e.u, e.v)) {
            mst.push_back(e);
            total += e.w;
        }
    }

    cout << "ALGORITHM:Kruskal\n";
    cout << "TOTAL_WEIGHT:" << total << "\n";
    cout << "EDGES:";
    for (int i = 0; i < (int)mst.size(); i++) {
        if (i) cout << ";";
        cout << mst[i].u << "," << mst[i].v << "," << mst[i].w;
    }
    cout << "\n";
}

// ─── 7. Prim MST ──────────────────────────────────────────────────
void prim(const Graph& G) {
    vector<int> key(G.N, INF), prev(G.N, -1);
    vector<bool> inMST(G.N, false);
    priority_queue<pair<int,int>, vector<pair<int,int>>, greater<>> pq;

    key[0] = 0;
    pq.push({0, 0});

    while (!pq.empty()) {
        auto [k, u] = pq.top(); pq.pop();
        if (inMST[u]) continue;
        inMST[u] = true;
        for (auto [v, w] : G.adj[u]) {
            if (!inMST[v] && w < key[v]) {
                key[v] = w;
                prev[v] = u;
                pq.push({key[v], v});
            }
        }
    }

    int total = 0;
    vector<Edge> mst;
    for (int i = 1; i < G.N; i++) {
        if (prev[i] != -1) {
            mst.push_back({prev[i], i, key[i]});
            total += key[i];
        }
    }

    cout << "ALGORITHM:Prim\n";
    cout << "TOTAL_WEIGHT:" << total << "\n";
    cout << "EDGES:";
    for (int i = 0; i < (int)mst.size(); i++) {
        if (i) cout << ";";
        cout << mst[i].u << "," << mst[i].v << "," << mst[i].w;
    }
    cout << "\n";
}

// ─── Main ─────────────────────────────────────────────────────────
int main(int argc, char* argv[]) {
    if (argc < 2) { cout << "ERROR:No command\n"; return 1; }
    string cmd = argv[1];

    Graph G = readGraph();

    if (cmd == "dijkstra" && argc == 4) {
        dijkstra(G, atoi(argv[2]), atoi(argv[3]));
    } else if (cmd == "bellman" && argc == 4) {
        bellmanFord(G, atoi(argv[2]), atoi(argv[3]));
    } else if (cmd == "floyd") {
        floydWarshall(G);
    } else if (cmd == "bfs" && argc == 3) {
        bfs(G, atoi(argv[2]));
    } else if (cmd == "dfs" && argc == 3) {
        dfs(G, atoi(argv[2]));
    } else if (cmd == "kruskal") {
        kruskal(G);
    } else if (cmd == "prim") {
        prim(G);
    } else {
        cout << "ERROR:Unknown command\n";
        return 1;
    }
    return 0;
}
