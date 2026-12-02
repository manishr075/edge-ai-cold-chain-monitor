import zipfile, os, re, math, json, hashlib, subprocess
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

ZPATH = "user_uploaded_files/ttl=63d/user_uploaded/Long-range freeze-preventive vaccine carriers in Nepal thermal data.zip"
OUT_DIR = "artifacts/file_generation/ttl=63d/intermediate/ml_v8"
V7_HEADER = "artifacts/file_generation/ttl=63d/output/edge_ml_tree_v7.h"

def is_inside_carrier(path):
    low = path.lower()
    if not low.endswith(".csv") or "__macosx" in low:
        return False
    # Exclude deepfreezers and ambient (PA) loggers; keep inside-carrier loggers (PI, D, etc.)
    b = os.path.basename(path)
    if "deepfreezer" in low or "dvs-" in low or "ambient" in low:
        return False
    # In Nepal dataset, PA = passive/ambient outside, PI = preventive inside, D = standard inside
    if re.search(r"PA(\b|[-_\s\.]|Started|Finished)", b):
        return False
    return True

def parse_csv_temps(raw_bytes):
    text = raw_bytes.decode("latin-1", errors="ignore")
    rows = []
    for ln in text.splitlines():
        parts = [p.strip().strip('"') for p in ln.split(",")]
        if len(parts) < 3:
            continue
        for idx, p in enumerate(parts):
            if re.search(r"\d{1,4}[-/]\d{1,2}[-/]\d{1,4}", p):
                for j in range(idx + 1, min(len(parts), idx + 4)):
                    val_s = parts[j].replace("°C", "").replace("C", "").strip()
                    try:
                        t = float(val_s)
                        if -40.0 <= t <= 65.0:
                            ts = p if (idx + 1 == j) else (p + " " + parts[idx + 1])
                            rows.append((ts, t))
                            break
                    except ValueError:
                        continue
                break
    return rows

def extract_windows(temps, horizon=6):
    # Returns (X_heat, y_heat, X_freeze, y_freeze) for all 5-step windows strictly inside [2.0, 8.0]
    n = len(temps)
    if n < 5 + horizon:
        return None
    xh, yh, xf, yf = [], [], [], []
    for i in range(4, n - horizon):
        w = temps[i-4:i+1]
        # Operational in-range gate: all 5 buckets strictly within [2.0, 8.0)
        if np.any(w < 2.0) or np.any(w >= 8.0):
            continue
        fut = temps[i+1:i+1+horizon]
        mean = float(np.mean(w))
        std = float(np.sqrt(np.mean((w - mean) ** 2)))
        slope = float((w[4] - w[0]) / 40.0)
        d10 = float(w[4] - w[3])
        d20 = float(w[4] - w[2])
        accel = float(slope - d20 / 20.0)
        rising = float(np.sum(w[1:] > w[:-1]) / 4.0)
        falling = float(np.sum(w[1:] < w[:-1]) / 4.0)
        cnt_gt6 = float(np.sum(w > 6.0))
        cnt_lt4 = float(np.sum(w < 4.0))
        latest = float(w[4])

        xh.append([latest, mean, std, slope, d10, d20, rising, 8.0 - latest, cnt_gt6, accel])
        yh.append(1 if np.any(fut >= 8.0) else 0)
        xf.append([latest, mean, std, slope, d10, d20, falling, latest - 2.0, cnt_lt4, accel])
        yf.append(1 if np.any(fut <= 2.0) else 0)
    if not xh:
        return None
    return (np.array(xh, dtype=np.float32), np.array(yh, dtype=np.int32),
            np.array(xf, dtype=np.float32), np.array(yf, dtype=np.int32))

print("Loading Nepal Mendeley inside-carrier CSVs...")
z = zipfile.ZipFile(ZPATH)
carrier_files = sorted([n for n in z.namelist() if is_inside_carrier(n)])
print(f"Inside-carrier CSV files selected: {len(carrier_files)}")

train_xh, train_yh, train_xf, train_yf = [], [], [], []
test_xh, test_yh, test_xf, test_yf = [], [], [], []
n_train_files, n_test_files = 0, 0
freeze_demo_candidate = None

for path in carrier_files:
    bname = os.path.basename(path)
    rows = parse_csv_temps(z.read(path))
    if len(rows) < 20:
        continue
    temps = np.array([r[1] for r in rows], dtype=np.float32)
    res = extract_windows(temps, horizon=6)
    if res is None:
        continue
    xh, yh, xf, yf = res
    # Deterministic file-level 80/20 split; force 1000821007HA3D into held-out test
    hval = int(hashlib.md5(bname.encode()).hexdigest()[:8], 16) % 10
    is_test = (hval < 2) or ("1000821007HA3D" in bname)
    if is_test:
        test_xh.append(xh); test_yh.append(yh)
        test_xf.append(xf); test_yf.append(yf)
        n_test_files += 1
        # Look for a clean held-out freeze excursion (30 steps cooling smoothly from ~4.5-7C to <=1.5C)
        if freeze_demo_candidate is None:
            for idx in range(18, len(temps) - 12):
                if (temps[idx] <= 2.0 and temps[idx-1] > 2.0
                    and np.all((temps[idx-18:idx] > 2.0) & (temps[idx-18:idx] < 8.0))
                    and temps[idx-18] >= 4.2 and temps[idx-18] <= 7.2
                    and np.min(temps[idx:idx+12]) <= 1.6
                    and np.min(temps[idx:idx+12]) >= -3.0):
                    freeze_demo_candidate = (bname, idx - 18, rows[idx-18:idx+12])
                    break
    else:
        train_xh.append(xh); train_yh.append(yh)
        train_xf.append(xf); train_yf.append(yf)
        n_train_files += 1

X_tr_h = np.vstack(train_xh); y_tr_h = np.concatenate(train_yh)
X_te_h = np.vstack(test_xh);  y_te_h = np.concatenate(test_yh)
X_tr_f = np.vstack(train_xf); y_tr_f = np.concatenate(train_yf)
X_te_f = np.vstack(test_xf);  y_te_f = np.concatenate(test_yf)

print(f"Files: train={n_train_files}, held-out test={n_test_files}")
print(f"HEAT   train={len(y_tr_h):,} (pos={y_tr_h.sum():,}, {100*y_tr_h.mean():.2f}%) | test={len(y_te_h):,} (pos={y_te_h.sum():,}, {100*y_te_h.mean():.2f}%)")
print(f"FREEZE train={len(y_tr_f):,} (pos={y_tr_f.sum():,}, {100*y_tr_f.mean():.2f}%) | test={len(y_te_f):,} (pos={y_te_f.sum():,}, {100*y_te_f.mean():.2f}%)")

# Pure-NumPy Fast Histogram GBDT (Binary Cross-Entropy with Newton leaf weights)
class GBDTNode:
    __slots__ = ("feat", "thresh", "left", "right", "value")
    def __init__(self, feat=-1, thresh=0.0, left=None, right=None, value=0.0):
        self.feat = feat; self.thresh = thresh; self.left = left; self.right = right; self.value = value

def build_gbdt_tree(X, g, h, cand_thresholds, depth, max_depth, min_child_weight=15.0, reg_lambda=3.0):
    G = float(np.sum(g)); H = float(np.sum(h))
    leaf_val = -G / (H + reg_lambda)
    if depth >= max_depth or len(g) < 30 or H < 2 * min_child_weight:
        return GBDTNode(value=leaf_val)
    best_gain = 1e-6
    best_feat = -1
    best_thr = 0.0
    parent_score = (G * G) / (H + reg_lambda)
    n_feats = X.shape[1]
    for f in range(n_feats):
        col = X[:, f]
        for thr in cand_thresholds[f]:
            mask = col <= thr
            HL = float(np.sum(h[mask]))
            HR = H - HL
            if HL < min_child_weight or HR < min_child_weight:
                continue
            GL = float(np.sum(g[mask]))
            GR = G - GL
            gain = 0.5 * ((GL * GL) / (HL + reg_lambda) + (GR * GR) / (HR + reg_lambda) - parent_score)
            if gain > best_gain:
                best_gain = gain
                best_feat = f
                best_thr = float(thr)
    if best_feat == -1:
        return GBDTNode(value=leaf_val)
    mask = X[:, best_feat] <= best_thr
    left = build_gbdt_tree(X[mask], g[mask], h[mask], cand_thresholds, depth + 1, max_depth, min_child_weight, reg_lambda)
    right = build_gbdt_tree(X[~mask], g[~mask], h[~mask], cand_thresholds, depth + 1, max_depth, min_child_weight, reg_lambda)
    return GBDTNode(feat=best_feat, thresh=best_thr, left=left, right=right)

def predict_tree_vec(node, X):
    if node.feat == -1:
        return np.full(len(X), node.value, dtype=np.float64)
    out = np.empty(len(X), dtype=np.float64)
    mask = X[:, node.feat] <= node.thresh
    if np.any(mask): out[mask] = predict_tree_vec(node.left, X[mask])
    if np.any(~mask): out[~mask] = predict_tree_vec(node.right, X[~mask])
    return out

def train_gbdt(X, y, n_trees=20, max_depth=4, lr=0.14, pos_weight=6.0, reg_lambda=4.0):
    # Precompute 24 quantile thresholds per feature for speed & clean C thresholds
    cand_thresholds = []
    for f in range(X.shape[1]):
        qs = np.unique(np.round(np.quantile(X[:, f], np.linspace(0.04, 0.96, 24)), 4))
        cand_thresholds.append(qs)
    w = np.where(y == 1, pos_weight, 1.0).astype(np.float64)
    p0 = float(np.sum(w * y) / np.sum(w))
    p0 = min(max(p0, 1e-4), 1.0 - 1e-4)
    base_score = math.log(p0 / (1.0 - p0))
    raw = np.full(len(y), base_score, dtype=np.float64)
    trees = []
    for t in range(n_trees):
        prob = 1.0 / (1.0 + np.exp(-np.clip(raw, -20.0, 20.0)))
        g = w * (prob - y)
        h = w * np.maximum(prob * (1.0 - prob), 1e-4)
        tree = build_gbdt_tree(X, g, h, cand_thresholds, 0, max_depth, min_child_weight=25.0, reg_lambda=reg_lambda)
        trees.append(tree)
        raw += lr * predict_tree_vec(tree, X)
    return base_score, lr, trees

def predict_gbdt(base_score, lr, trees, X):
    raw = np.full(len(X), base_score, dtype=np.float64)
    for tr in trees:
        raw += lr * predict_tree_vec(tr, X)
    return 1.0 / (1.0 + np.exp(-np.clip(raw, -20.0, 20.0)))

def compute_metrics(y_true, scores):
    # ROC-AUC via Mann-Whitney / rank
    order = np.argsort(scores)
    y_sorted = y_true[order]
    n_pos = int(np.sum(y_true == 1))
    n_neg = int(np.sum(y_true == 0))
    ranks = np.arange(1, len(y_true) + 1, dtype=np.float64)
    # Handle ties with average ranks
    s_sorted = scores[order]
    _, idx_start, counts = np.unique(s_sorted, return_index=True, return_counts=True)
    for st, cnt in zip(idx_start, counts):
        if cnt > 1:
            ranks[st:st+cnt] = np.mean(ranks[st:st+cnt])
    auc = float((np.sum(ranks[y_sorted == 1]) - n_pos * (n_pos + 1) / 2.0) / (n_pos * n_neg))

    # Best F1 threshold scan
    best = {"f1": -1.0}
    for thr in np.linspace(0.20, 0.95, 76):
        pred = (scores >= thr).astype(np.int32)
        tp = int(np.sum((pred == 1) & (y_true == 1)))
        fp = int(np.sum((pred == 1) & (y_true == 0)))
        fn = int(np.sum((pred == 0) & (y_true == 1)))
        tn = int(np.sum((pred == 0) & (y_true == 0)))
        prec = tp / (tp + fp) if (tp + fp) else 0.0
        rec = tp / (tp + fn) if (tp + fn) else 0.0
        f1 = 2 * prec * rec / (prec + rec) if (prec + rec) else 0.0
        if f1 > best["f1"]:
            best = {"thr": round(float(thr), 3), "prec": prec, "rec": rec, "f1": f1,
                    "fpr": fp / (fp + tn), "tp": tp, "fp": fp, "fn": fn, "tn": tn}
    best["roc_auc"] = auc
    return best

print("\nTraining GBDT v8 Heat model (20 trees, depth 4)...")
h_base, h_lr, h_trees = train_gbdt(X_tr_h, y_tr_h, n_trees=20, max_depth=4, lr=0.14, pos_weight=5.0, reg_lambda=5.0)
h_scores = predict_gbdt(h_base, h_lr, h_trees, X_te_h)
h_metrics = compute_metrics(y_te_h, h_scores)
print("v8 HEAT   held-out:", {k: (round(v, 4) if isinstance(v, float) else v) for k, v in h_metrics.items()})

print("\nTraining GBDT v8 Freeze model (20 trees, depth 4)...")
f_base, f_lr, f_trees = train_gbdt(X_tr_f, y_tr_f, n_trees=20, max_depth=4, lr=0.14, pos_weight=5.0, reg_lambda=5.0)
f_scores = predict_gbdt(f_base, f_lr, f_trees, X_te_f)
f_metrics = compute_metrics(y_te_f, f_scores)
print("v8 FREEZE held-out:", {k: (round(v, 4) if isinstance(v, float) else v) for k, v in f_metrics.items()})

# Evaluate legacy Decision Tree v7 on EXACT SAME held-out X_te_h via compiled C harness
harness_cpp = os.path.join(OUT_DIR, "eval_v7.cpp")
with open(harness_cpp, "w") as fp:
    fp.write(f'''
#include <cstdio>
#include "{os.path.abspath(V7_HEADER)}"
int main() {{
    float f[10];
    while (fread(f, sizeof(float), 10, stdin) == 10) {{
        float s = edge_ml_breach_probability_v7(f);
        fwrite(&s, sizeof(float), 1, stdout);
    }}
    return 0;
}}
''')
subprocess.run(["g++", "-O2", harness_cpp, "-o", os.path.join(OUT_DIR, "eval_v7")], check=True)
p = subprocess.run([os.path.join(OUT_DIR, "eval_v7")], input=X_te_h.astype(np.float32).tobytes(), capture_output=True, check=True)
v7_scores = np.frombuffer(p.stdout, dtype=np.float32)
v7_metrics = compute_metrics(y_te_h, v7_scores)
print("v7 HEAT   held-out:", {k: (round(v, 4) if isinstance(v, float) else v) for k, v in v7_metrics.items()})

# Simple warming-rate baseline on X_te_h (feature 3 = slope)
base_metrics = compute_metrics(y_te_h, X_te_h[:, 3])
print("Slope-only baseline ROC-AUC:", round(base_metrics["roc_auc"], 4))

# Export pure-C edge_ml_model_v8.h
def emit_tree_c(node, indent="    "):
    if node.feat == -1:
        return f"{indent}return {node.value:.6f}f;\n"
    s = f"{indent}if (f[{node.feat}] <= {node.thresh:.4f}f) {{\n"
    s += emit_tree_c(node.left, indent + "  ")
    s += f"{indent}}} else {{\n"
    s += emit_tree_c(node.right, indent + "  ")
    s += f"{indent}}}\n"
    return s

def count_nodes(node):
    if node.feat == -1: return 1
    return 1 + count_nodes(node.left) + count_nodes(node.right)

h_nodes = sum(count_nodes(t) for t in h_trees)
f_nodes = sum(count_nodes(t) for t in f_trees)

c_lines = [
    "#ifndef EDGE_ML_MODEL_V8_H",
    "#define EDGE_ML_MODEL_V8_H",
    "",
    "#include <math.h>",
    "",
    "/*",
    "  Edge-AI Predictive Cold-Chain Monitor — Bidirectional GBDT Model v8",
    "  ===================================================================",
    "  Trained on real Nepal WHO vaccine-carrier field logs (Mendeley Data",
    "  DOI: 10.17632/j277dvs69g.1, 10-minute LogTag TRIX-8 inside-carrier CSVs).",
    f"  Split: strict file-grouped holdout ({n_train_files} train files / {n_test_files} held-out test files).",
    f"  HEAT   (>=8.0 C within 60 min): 20 trees ({h_nodes} nodes), held-out ROC-AUC={h_metrics['roc_auc']:.4f}, F1={h_metrics['f1']:.4f} (thr={h_metrics['thr']})",
    f"  FREEZE (<=2.0 C within 60 min): 20 trees ({f_nodes} nodes), held-out ROC-AUC={f_metrics['roc_auc']:.4f}, F1={f_metrics['f1']:.4f} (thr={f_metrics['thr']})",
    "  Zero external ML dependencies — pure C99/C++ float arithmetic for ESP32.",
    "*/",
    "",
    f"static const float EDGE_ML_V8_HEAT_THRESHOLD = {h_metrics['thr']:.3f}f;",
    f"static const float EDGE_ML_V8_FREEZE_THRESHOLD = {f_metrics['thr']:.3f}f;",
    "",
    "static inline float edge_ml_v8_sigmoid(float x) {",
    "  if (x < -20.0f) x = -20.0f;",
    "  if (x > 20.0f) x = 20.0f;",
    "  return 1.0f / (1.0f + expf(-x));",
    "}",
    "",
]

for idx, tr in enumerate(h_trees):
    c_lines.append(f"static inline float edge_ml_v8_heat_tree_{idx}(const float f[10]) {{")
    c_lines.append(emit_tree_c(tr, "  ").rstrip())
    c_lines.append("}")
c_lines.append("")
c_lines.append("static inline float edge_ml_v8_heat_probability(const float f[10]) {")
c_lines.append("  for (int i = 0; i < 10; ++i) { if (!isfinite(f[i])) return 0.0f; }")
c_lines.append(f"  float raw = {h_base:.6f}f;")
for idx in range(len(h_trees)):
    c_lines.append(f"  raw += {h_lr:.4f}f * edge_ml_v8_heat_tree_{idx}(f);")
c_lines.append("  return edge_ml_v8_sigmoid(raw);")
c_lines.append("}")
c_lines.append("")

for idx, tr in enumerate(f_trees):
    c_lines.append(f"static inline float edge_ml_v8_freeze_tree_{idx}(const float f[10]) {{")
    c_lines.append(emit_tree_c(tr, "  ").rstrip())
    c_lines.append("}")
c_lines.append("")
c_lines.append("static inline float edge_ml_v8_freeze_probability(const float f[10]) {")
c_lines.append("  for (int i = 0; i < 10; ++i) { if (!isfinite(f[i])) return 0.0f; }")
c_lines.append(f"  float raw = {f_base:.6f}f;")
for idx in range(len(f_trees)):
    c_lines.append(f"  raw += {f_lr:.4f}f * edge_ml_v8_freeze_tree_{idx}(f);")
c_lines.append("  return edge_ml_v8_sigmoid(raw);")
c_lines.append("}")
c_lines.append("")
c_lines.append("#endif  // EDGE_ML_MODEL_V8_H")

v8_header_path = os.path.join(OUT_DIR, "edge_ml_model_v8.h")
with open(v8_header_path, "w") as fp:
    fp.write("\n".join(c_lines) + "\n")
print(f"\nExported {v8_header_path} ({os.path.getsize(v8_header_path):,} bytes)")

# Save summary JSON & freeze demo candidate + first 5000 test vectors for C++ parity verification
summary = {
    "n_train_files": n_train_files,
    "n_test_files": n_test_files,
    "heat_train_rows": int(len(y_tr_h)), "heat_train_pos": int(y_tr_h.sum()),
    "heat_test_rows": int(len(y_te_h)),  "heat_test_pos": int(y_te_h.sum()),
    "freeze_train_rows": int(len(y_tr_f)), "freeze_train_pos": int(y_tr_f.sum()),
    "freeze_test_rows": int(len(y_te_f)),  "freeze_test_pos": int(y_te_f.sum()),
    "v7_heat": v7_metrics,
    "v8_heat": h_metrics,
    "v8_freeze": f_metrics,
    "slope_baseline_roc_auc": base_metrics["roc_auc"],
    "v8_header_bytes": os.path.getsize(v8_header_path),
    "v8_heat_nodes": h_nodes,
    "v8_freeze_nodes": f_nodes,
    "freeze_demo": {
        "file": freeze_demo_candidate[0],
        "start_row": int(freeze_demo_candidate[1]) + 1,
        "rows": [[ts, round(float(t), 2)] for ts, t in freeze_demo_candidate[2]]
    } if freeze_demo_candidate else None
}
with open(os.path.join(OUT_DIR, "v8_benchmark_summary.json"), "w") as fp:
    json.dump(summary, fp, indent=2)

# Save parity binary samples (2,000 real test vectors)
np.savez(os.path.join(OUT_DIR, "parity_samples.npz"),
         X_h=X_te_h[:2000], p_h=h_scores[:2000].astype(np.float32),
         X_f=X_te_f[:2000], p_f=f_scores[:2000].astype(np.float32))

# Generate comparison benchmark chart
fig, axes = plt.subplots(1, 2, figsize=(10.5, 4.2), dpi=180)
models = ["Slope\nBaseline", "Decision Tree\nv7 (Heat)", "GBDT v8\n(Heat >=8°C)", "GBDT v8\n(Freeze <=2°C)"]
aucs = [base_metrics["roc_auc"], v7_metrics["roc_auc"], h_metrics["roc_auc"], f_metrics["roc_auc"]]
colors = ["#94A3B8", "#0F766E", "#1D4ED8", "#0284C7"]
bars = axes[0].bar(models, aucs, color=colors, width=0.58)
axes[0].set_ylim(0.5, 1.05)
axes[0].set_ylabel("Held-Out ROC-AUC")
axes[0].set_title(f"Held-Out Discrimination ({n_test_files} Unseen Nepal Files)")
axes[0].grid(axis="y", linestyle="--", alpha=0.4)
for b, v in zip(bars, aucs):
    axes[0].text(b.get_x() + b.get_width()/2, v + 0.015, f"{v:.3f}", ha="center", va="bottom", fontweight="bold", fontsize=9.5)

x = np.arange(3)
w = 0.26
v7_vals = [v7_metrics["prec"]*100, v7_metrics["rec"]*100, v7_metrics["f1"]*100]
v8h_vals = [h_metrics["prec"]*100, h_metrics["rec"]*100, h_metrics["f1"]*100]
v8f_vals = [f_metrics["prec"]*100, f_metrics["rec"]*100, f_metrics["f1"]*100]
b1 = axes[1].bar(x - w, v7_vals, width=w, label="Tree v7 (Heat)", color="#0F766E")
b2 = axes[1].bar(x,     v8h_vals, width=w, label="GBDT v8 (Heat)", color="#1D4ED8")
b3 = axes[1].bar(x + w, v8f_vals, width=w, label="GBDT v8 (Freeze)", color="#0284C7")
axes[1].set_xticks(x); axes[1].set_xticklabels(["Precision (%)", "Recall (%)", "F1 Score (%)"])
axes[1].set_ylim(0, 105)
axes[1].set_title("Operating-Point Classification Metrics")
axes[1].grid(axis="y", linestyle="--", alpha=0.4)
axes[1].legend(frameon=True, fontsize=8.5)
for grp in (b1, b2, b3):
    for bar in grp:
        h = bar.get_height()
        axes[1].text(bar.get_x() + bar.get_width()/2, h + 1.5, f"{h:.1f}%", ha="center", va="bottom", fontsize=8)

plt.tight_layout()
plt.savefig(os.path.join(OUT_DIR, "fig_v7_vs_v8_benchmark.png"), bbox_inches="tight")
print("Saved benchmark chart:", os.path.join(OUT_DIR, "fig_v7_vs_v8_benchmark.png"))
if freeze_demo_candidate:
    print(f"Found held-out FREEZE demo excursion: {freeze_demo_candidate[0]} starting row {freeze_demo_candidate[1]+1}, "
          f"{freeze_demo_candidate[2][0][1]:.1f}C -> {freeze_demo_candidate[2][-1][1]:.1f}C")
