from flask import Flask, request, jsonify, send_from_directory
import subprocess, os, sys

app = Flask(__name__, static_folder='static')

BINARY = os.path.join(os.path.dirname(__file__), 'campus_engine')
if sys.platform == 'win32':
    BINARY += '.exe'

# ─── Default campus graph ─────────────────────────────────────────
# 12 nodes, edges with realistic metre distances
DEFAULT_NODES = [
    "Main Gate",    # 0
    "Admin Block",  # 1
    "Library",      # 2
    "CS Lab",       # 3
    "Canteen",      # 4
    "Hostel A",     # 5
    "Hostel B",     # 6
    "Sports Ground",# 7
    "Auditorium",   # 8
    "Medical",      # 9
    "Workshop",     # 10
    "Parking",      # 11
]

DEFAULT_EDGES = [
    # u, v, weight(metres)
    (0, 1, 120),
    (0, 11, 80),
    (1, 2, 200),
    (1, 8, 150),
    (1, 4, 180),
    (2, 3, 100),
    (2, 9, 220),
    (3, 4, 130),
    (3, 10, 170),
    (4, 5, 250),
    (4, 6, 260),
    (4, 7, 300),
    (5, 6, 120),
    (5, 9, 280),
    (6, 7, 200),
    (7, 8, 190),
    (8, 11, 140),
    (9, 10, 160),
    (10, 11, 210),
    (11, 1, 100),
]

# Negative-weight demo edges (for Bellman-Ford comparison)
# We make a few edges "negative" conceptually (e.g. shortcut tunnels/discounts)
NEGATIVE_EDGES = [
    (0, 1, 120),
    (0, 11, 80),
    (1, 2, -30),   # shortcut tunnel Main Gate → Library
    (1, 8, 150),
    (1, 4, 180),
    (2, 3, 100),
    (2, 9, 220),
    (3, 4, -50),   # shortcut CS Lab → Canteen
    (3, 10, 170),
    (4, 5, 250),
    (4, 6, 260),
    (4, 7, 300),
    (5, 6, 120),
    (5, 9, 280),
    (6, 7, 200),
    (7, 8, 190),
    (8, 11, 140),
    (9, 10, 160),
    (10, 11, 210),
    (11, 1, 100),
]

def build_graph_input(edges):
    N = len(DEFAULT_NODES)
    M = len(edges)
    lines = [f"{N} {M}"]
    lines.append(" ".join(n.replace(" ", "_") for n in DEFAULT_NODES))
    for u, v, w in edges:
        lines.append(f"{u} {v} {w}")
    return "\n".join(lines)

def run_engine(cmd_args, graph_input):
    try:
        result = subprocess.run(
            [BINARY] + cmd_args,
            input=graph_input, capture_output=True, text=True, timeout=10
        )
        out = result.stdout.strip()
        data = {}
        for line in out.splitlines():
            if ':' in line:
                k, _, v = line.partition(':')
                data[k] = v
        if 'ERROR' in data:
            return None, data['ERROR']
        return data, None
    except FileNotFoundError:
        return None, 'C++ binary not found. Please compile first.'
    except subprocess.TimeoutExpired:
        return None, 'Computation timed out.'
    except Exception as e:
        return None, str(e)

def parse_path(s):
    if not s: return []
    return [int(x) for x in s.split(',') if x != '']

def parse_edges(s):
    if not s: return []
    result = []
    for part in s.split(';'):
        parts = part.split(',')
        if len(parts) == 3:
            result.append({'u': int(parts[0]), 'v': int(parts[1]), 'w': int(parts[2])})
    return result

# ─── Routes ───────────────────────────────────────────────────────
@app.route('/')
def index():
    return send_from_directory('static', 'index.html')

@app.route('/api/graph')
def get_graph():
    return jsonify({
        'nodes': DEFAULT_NODES,
        'edges': [{'u': u, 'v': v, 'w': w} for u, v, w in DEFAULT_EDGES],
        'negative_edges': [{'u': u, 'v': v, 'w': w} for u, v, w in NEGATIVE_EDGES],
    })

@app.route('/api/dijkstra', methods=['POST'])
def api_dijkstra():
    body = request.get_json()
    src, dst = body.get('src', 0), body.get('dst', 2)
    gi = build_graph_input(DEFAULT_EDGES)
    data, err = run_engine(['dijkstra', str(src), str(dst)], gi)
    if err: return jsonify({'error': err}), 500
    return jsonify({
        'algorithm': 'Dijkstra',
        'src': src, 'dst': dst,
        'dist': int(data.get('DIST', -1)),
        'path': parse_path(data.get('PATH', '')),
        'all_dists': [int(x) for x in data.get('ALL_DISTS', '').split(',') if x],
    })

@app.route('/api/bellman', methods=['POST'])
def api_bellman():
    body = request.get_json()
    src, dst = body.get('src', 0), body.get('dst', 2)
    use_neg = body.get('negative', False)
    edges = NEGATIVE_EDGES if use_neg else DEFAULT_EDGES
    gi = build_graph_input(edges)
    data, err = run_engine(['bellman', str(src), str(dst)], gi)
    if err: return jsonify({'error': err}), 500
    return jsonify({
        'algorithm': 'Bellman-Ford',
        'src': src, 'dst': dst,
        'dist': int(data.get('DIST', -1)),
        'path': parse_path(data.get('PATH', '')),
        'neg_cycle': data.get('NEG_CYCLE') == 'yes',
        'all_dists': [int(x) for x in data.get('ALL_DISTS', '').split(',') if x],
        'used_negative': use_neg,
    })

@app.route('/api/floyd', methods=['POST'])
def api_floyd():
    gi = build_graph_input(DEFAULT_EDGES)
    data, err = run_engine(['floyd'], gi)
    if err: return jsonify({'error': err}), 500
    n = int(data.get('N', len(DEFAULT_NODES)))
    flat = [int(x) for x in data.get('MATRIX', '').split(',') if x != '']
    matrix = [flat[i*n:(i+1)*n] for i in range(n)]
    return jsonify({'algorithm': 'Floyd-Warshall', 'n': n, 'matrix': matrix})

@app.route('/api/bfs', methods=['POST'])
def api_bfs():
    body = request.get_json()
    src = body.get('src', 0)
    gi = build_graph_input(DEFAULT_EDGES)
    data, err = run_engine(['bfs', str(src)], gi)
    if err: return jsonify({'error': err}), 500
    levels_raw = data.get('LEVELS', '')
    prev_raw   = data.get('PREV', '')
    return jsonify({
        'algorithm': 'BFS',
        'src': src,
        'order': parse_path(data.get('ORDER', '')),
        'levels': [int(x) for x in levels_raw.split(',') if x != ''],
        'prev':   [int(x) for x in prev_raw.split(',') if x != ''],
    })

@app.route('/api/dfs', methods=['POST'])
def api_dfs():
    body = request.get_json()
    src = body.get('src', 0)
    gi = build_graph_input(DEFAULT_EDGES)
    data, err = run_engine(['dfs', str(src)], gi)
    if err: return jsonify({'error': err}), 500
    prev_raw = data.get('PREV', '')
    return jsonify({
        'algorithm': 'DFS',
        'src': src,
        'order': parse_path(data.get('ORDER', '')),
        'prev':  [int(x) for x in prev_raw.split(',') if x != ''],
    })

@app.route('/api/kruskal', methods=['POST'])
def api_kruskal():
    gi = build_graph_input(DEFAULT_EDGES)
    data, err = run_engine(['kruskal'], gi)
    if err: return jsonify({'error': err}), 500
    return jsonify({
        'algorithm': 'Kruskal',
        'total_weight': int(data.get('TOTAL_WEIGHT', 0)),
        'edges': parse_edges(data.get('EDGES', '')),
    })

@app.route('/api/prim', methods=['POST'])
def api_prim():
    gi = build_graph_input(DEFAULT_EDGES)
    data, err = run_engine(['prim'], gi)
    if err: return jsonify({'error': err}), 500
    return jsonify({
        'algorithm': 'Prim',
        'total_weight': int(data.get('TOTAL_WEIGHT', 0)),
        'edges': parse_edges(data.get('EDGES', '')),
    })

if __name__ == '__main__':
    print("\n╔══════════════════════════════════════════╗")
    print("║  Campus Nav Server  →  port 5000         ║")
    print("╚══════════════════════════════════════════╝")
    print("  Open: http://localhost:5000\n")
    app.run(debug=False, port=5000)
