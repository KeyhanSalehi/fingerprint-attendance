"""
server.py - Time & Attendance PC Backend + Web Dashboard
Author: Salehi.K

Flask server that:
  - receives attendance punches from the ESP8266 terminal(s) and appends them
    to a structured CSV log (Excel-ready, PostgreSQL-friendly),
  - keeps a small user registry (fingerprint_ID -> name) in a second CSV,
  - serves a live web dashboard showing who is currently clocked in, the full
    punch history, and a user management panel.

CSV files (created automatically next to this script):
  attendance_log.csv : timestamp_iso, timestamp_unix, device_id,
                       fingerprint_ID, action
  users.csv          : fingerprint_ID, name, created_iso

HTTP API:
  GET  /                  -> web dashboard (HTML)
  POST /punch             -> ESP8266 punch  {device_id, fingerprint_ID, action}
  GET  /health            -> liveness probe
  GET  /api/summary       -> counts + who is currently clocked in
  GET  /api/punches?n=    -> recent punches (joined with user names)
  GET  /api/users         -> list users
  POST /api/users         -> add/update a user  {fingerprint_ID, name}
  DELETE /api/users/<id>  -> remove a user

Run:
    pip install -r requirements.txt
    python server.py            # listens on 0.0.0.0:5000
"""

import csv
import os
import threading
from datetime import datetime, timezone

from flask import Flask, request, jsonify, Response

# --------------------------------------------------------------------------
# Configuration
# --------------------------------------------------------------------------
HOST = "0.0.0.0"          # listen on all interfaces so the ESP can reach us
PORT = 5000
BASE_DIR = os.path.dirname(__file__)
CSV_PATH = os.path.join(BASE_DIR, "attendance_log.csv")
USERS_PATH = os.path.join(BASE_DIR, "users.csv")
CSV_FIELDS = ["timestamp_iso", "timestamp_unix", "device_id",
              "fingerprint_ID", "action"]
USER_FIELDS = ["fingerprint_ID", "name", "created_iso"]
VALID_ACTIONS = {"clock_in", "clock_out"}

app = Flask(__name__)
_csv_lock = threading.Lock()     # serialize punch-log writes
_users_lock = threading.Lock()   # serialize user-registry writes


# --------------------------------------------------------------------------
# Time helper
# --------------------------------------------------------------------------
def _now():
    """Timezone-aware 'now' in the machine's local timezone."""
    return datetime.now(timezone.utc).astimezone()


# --------------------------------------------------------------------------
# Attendance-log CSV helpers
# --------------------------------------------------------------------------
def _ensure_csv() -> None:
    if not os.path.exists(CSV_PATH):
        with open(CSV_PATH, "w", newline="", encoding="utf-8") as f:
            csv.writer(f).writerow(CSV_FIELDS)


def _append_row(row: dict) -> None:
    with _csv_lock:
        _ensure_csv()
        with open(CSV_PATH, "a", newline="", encoding="utf-8") as f:
            csv.DictWriter(f, fieldnames=CSV_FIELDS).writerow(row)


def _read_punches() -> list:
    if not os.path.exists(CSV_PATH):
        return []
    with _csv_lock, open(CSV_PATH, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


# --------------------------------------------------------------------------
# User-registry CSV helpers
# --------------------------------------------------------------------------
def _ensure_users() -> None:
    if not os.path.exists(USERS_PATH):
        with open(USERS_PATH, "w", newline="", encoding="utf-8") as f:
            csv.writer(f).writerow(USER_FIELDS)


def _read_users() -> dict:
    """Return {fingerprint_ID(str): {name, created_iso}}."""
    _ensure_users()
    users = {}
    with _users_lock, open(USERS_PATH, newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            users[str(row["fingerprint_ID"])] = {
                "name": row.get("name", ""),
                "created_iso": row.get("created_iso", ""),
            }
    return users


def _write_users(users: dict) -> None:
    with _users_lock, open(USERS_PATH, "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=USER_FIELDS)
        w.writeheader()
        for fid, info in sorted(users.items(), key=lambda kv: int(kv[0])):
            w.writerow({"fingerprint_ID": fid,
                        "name": info["name"],
                        "created_iso": info["created_iso"]})


def _upsert_user(fid: int, name: str) -> None:
    users = _read_users()
    key = str(fid)
    if key in users:
        users[key]["name"] = name
    else:
        users[key] = {"name": name, "created_iso": _now().isoformat(timespec="seconds")}
    _write_users(users)


# --------------------------------------------------------------------------
# Derived state
# --------------------------------------------------------------------------
def _build_summary():
    """Compute per-user latest action and current presence."""
    punches = _read_punches()
    users = _read_users()

    # latest action per fingerprint id, in file order (chronological)
    latest = {}
    for p in punches:
        fid = str(p.get("fingerprint_ID", ""))
        latest[fid] = p

    present = []
    for fid, p in latest.items():
        if p.get("action") == "clock_in":
            present.append({
                "fingerprint_ID": fid,
                "name": users.get(fid, {}).get("name", f"ID {fid}"),
                "since": p.get("timestamp_iso", ""),
            })
    present.sort(key=lambda x: x["since"])

    return {
        "total_users": len(users),
        "total_punches": len(punches),
        "currently_in": len(present),
        "present": present,
    }


def _punches_joined(limit=50):
    punches = _read_punches()
    users = _read_users()
    out = []
    for p in punches[-limit:][::-1]:        # newest first
        fid = str(p.get("fingerprint_ID", ""))
        out.append({
            "timestamp_iso": p.get("timestamp_iso", ""),
            "device_id": p.get("device_id", ""),
            "fingerprint_ID": fid,
            "name": users.get(fid, {}).get("name", f"ID {fid}"),
            "action": p.get("action", ""),
        })
    return out


# --------------------------------------------------------------------------
# Device endpoint
# --------------------------------------------------------------------------
@app.post("/punch")
def punch():
    """Receive an attendance punch from the ESP8266 and log it."""
    data = request.get_json(silent=True)
    if not isinstance(data, dict):
        return jsonify(error="expected JSON object"), 400

    fid = data.get("fingerprint_ID")
    try:
        fid = int(fid)
    except (TypeError, ValueError):
        return jsonify(error="fingerprint_ID must be an integer"), 400

    action = str(data.get("action", "")).strip()
    if action not in VALID_ACTIONS:
        return jsonify(error=f"action must be one of {sorted(VALID_ACTIONS)}"), 400

    device_id = str(data.get("device_id", "unknown")).strip() or "unknown"

    now = _now()
    row = {
        "timestamp_iso": now.isoformat(timespec="seconds"),
        "timestamp_unix": int(now.timestamp()),
        "device_id": device_id,
        "fingerprint_ID": fid,
        "action": action,
    }

    try:
        _append_row(row)
    except OSError as exc:
        app.logger.error("CSV write failed: %s", exc)
        return jsonify(error="storage failure"), 500

    # Auto-register unknown IDs so they show up in the dashboard immediately.
    if str(fid) not in _read_users():
        _upsert_user(fid, f"ID {fid}")

    app.logger.info("punch %s id=%s %s", device_id, fid, action)
    return jsonify(status="ok", logged=row), 201


# --------------------------------------------------------------------------
# JSON API for the dashboard
# --------------------------------------------------------------------------
@app.get("/health")
def health():
    return jsonify(status="up", csv=os.path.basename(CSV_PATH)), 200


@app.get("/api/summary")
def api_summary():
    return jsonify(_build_summary()), 200


@app.get("/api/punches")
def api_punches():
    try:
        n = max(1, min(int(request.args.get("n", 50)), 1000))
    except ValueError:
        n = 50
    return jsonify(rows=_punches_joined(n)), 200


@app.get("/api/users")
def api_users():
    users = _read_users()
    rows = [{"fingerprint_ID": fid, **info}
            for fid, info in sorted(users.items(), key=lambda kv: int(kv[0]))]
    return jsonify(rows=rows), 200


@app.post("/api/users")
def api_add_user():
    data = request.get_json(silent=True) or {}
    try:
        fid = int(data.get("fingerprint_ID"))
    except (TypeError, ValueError):
        return jsonify(error="fingerprint_ID must be an integer"), 400
    name = str(data.get("name", "")).strip()
    if not name:
        return jsonify(error="name is required"), 400
    _upsert_user(fid, name)
    return jsonify(status="ok"), 201


@app.delete("/api/users/<int:fid>")
def api_delete_user(fid):
    users = _read_users()
    if str(fid) in users:
        del users[str(fid)]
        _write_users(users)
        return jsonify(status="ok"), 200
    return jsonify(error="not found"), 404


# --------------------------------------------------------------------------
# Web dashboard
# --------------------------------------------------------------------------
@app.get("/")
def dashboard():
    return Response(DASHBOARD_HTML, mimetype="text/html")


DASHBOARD_HTML = r"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Attendance Dashboard</title>
<style>
  :root{
    --bg:#0f172a; --panel:#1e293b; --panel2:#243449; --line:#334155;
    --txt:#e2e8f0; --muted:#94a3b8; --accent:#38bdf8;
    --in:#22c55e; --out:#f87171;
  }
  *{box-sizing:border-box}
  body{margin:0;font-family:system-ui,Segoe UI,Roboto,sans-serif;
       background:var(--bg);color:var(--txt)}
  header{padding:20px 28px;border-bottom:1px solid var(--line);
         display:flex;align-items:center;justify-content:space-between}
  header h1{margin:0;font-size:20px;letter-spacing:.3px}
  header .dot{display:inline-block;width:9px;height:9px;border-radius:50%;
              background:var(--out);margin-right:7px;vertical-align:middle}
  header .dot.live{background:var(--in);box-shadow:0 0 8px var(--in)}
  .wrap{max-width:1100px;margin:0 auto;padding:24px 28px}
  .cards{display:grid;grid-template-columns:repeat(3,1fr);gap:16px;margin-bottom:24px}
  .card{background:var(--panel);border:1px solid var(--line);border-radius:14px;
        padding:18px 20px}
  .card .label{color:var(--muted);font-size:13px;text-transform:uppercase;
               letter-spacing:.6px}
  .card .value{font-size:34px;font-weight:700;margin-top:6px}
  .grid{display:grid;grid-template-columns:1fr 1fr;gap:20px}
  @media(max-width:820px){.cards{grid-template-columns:1fr}.grid{grid-template-columns:1fr}}
  .panel{background:var(--panel);border:1px solid var(--line);border-radius:14px;
         overflow:hidden}
  .panel h2{margin:0;padding:14px 18px;font-size:15px;border-bottom:1px solid var(--line);
            background:var(--panel2)}
  table{width:100%;border-collapse:collapse;font-size:14px}
  th,td{text-align:left;padding:10px 18px;border-bottom:1px solid var(--line)}
  th{color:var(--muted);font-weight:600;font-size:12px;text-transform:uppercase}
  tr:last-child td{border-bottom:none}
  .tag{padding:3px 10px;border-radius:999px;font-size:12px;font-weight:600}
  .tag.in{background:rgba(34,197,94,.15);color:var(--in)}
  .tag.out{background:rgba(248,113,113,.15);color:var(--out)}
  .empty{padding:22px 18px;color:var(--muted)}
  form.add{display:flex;gap:8px;padding:14px 18px;flex-wrap:wrap}
  input{background:var(--bg);border:1px solid var(--line);color:var(--txt);
        padding:9px 12px;border-radius:9px;font-size:14px}
  input#fid{width:90px}
  input#name{flex:1;min-width:120px}
  button{background:var(--accent);border:none;color:#04222f;font-weight:700;
         padding:9px 16px;border-radius:9px;cursor:pointer;font-size:14px}
  button.del{background:transparent;color:var(--out);border:1px solid var(--out);
             padding:4px 10px;font-size:12px}
  .muted{color:var(--muted)}
  footer{padding:18px 28px;color:var(--muted);font-size:12px;text-align:center}
</style>
</head>
<body>
<header>
  <h1>🕒 Attendance Dashboard</h1>
  <span><span id="livedot" class="dot"></span><span id="livetxt" class="muted">connecting…</span></span>
</header>

<div class="wrap">
  <div class="cards">
    <div class="card"><div class="label">Currently In</div><div id="c_in" class="value">–</div></div>
    <div class="card"><div class="label">Registered Users</div><div id="c_users" class="value">–</div></div>
    <div class="card"><div class="label">Total Punches</div><div id="c_punch" class="value">–</div></div>
  </div>

  <div class="grid">
    <div class="panel">
      <h2>Present Now</h2>
      <table><thead><tr><th>Name</th><th>ID</th><th>Since</th></tr></thead>
      <tbody id="present"></tbody></table>
      <div id="present_empty" class="empty" style="display:none">Nobody is clocked in.</div>
    </div>

    <div class="panel">
      <h2>Users</h2>
      <form class="add" id="userForm">
        <input id="fid" type="number" min="1" placeholder="ID" required>
        <input id="name" type="text" placeholder="Full name" required>
        <button type="submit">Add / Update</button>
      </form>
      <table><thead><tr><th>ID</th><th>Name</th><th></th></tr></thead>
      <tbody id="users"></tbody></table>
    </div>
  </div>

  <div class="panel" style="margin-top:20px">
    <h2>Recent Activity</h2>
    <table><thead><tr><th>Time</th><th>Name</th><th>ID</th><th>Action</th><th>Device</th></tr></thead>
    <tbody id="log"></tbody></table>
    <div id="log_empty" class="empty" style="display:none">No punches yet.</div>
  </div>
</div>

<footer>ESP8266 Time &amp; Attendance · auto-refreshes every 3s · Salehi.K</footer>

<script>
const $ = s => document.querySelector(s);

function fmt(iso){
  if(!iso) return "";
  const d = new Date(iso);
  return isNaN(d) ? iso : d.toLocaleString();
}

async function refresh(){
  try{
    const [sum, punches, users] = await Promise.all([
      fetch("/api/summary").then(r=>r.json()),
      fetch("/api/punches?n=50").then(r=>r.json()),
      fetch("/api/users").then(r=>r.json()),
    ]);

    $("#livedot").classList.add("live");
    $("#livetxt").textContent = "live";
    $("#livetxt").className = "";

    $("#c_in").textContent = sum.currently_in;
    $("#c_users").textContent = sum.total_users;
    $("#c_punch").textContent = sum.total_punches;

    // present
    const pres = $("#present"); pres.innerHTML = "";
    sum.present.forEach(p=>{
      pres.insertAdjacentHTML("beforeend",
        `<tr><td>${p.name}</td><td class="muted">${p.fingerprint_ID}</td><td class="muted">${fmt(p.since)}</td></tr>`);
    });
    $("#present_empty").style.display = sum.present.length ? "none":"block";

    // users
    const ut = $("#users"); ut.innerHTML = "";
    users.rows.forEach(u=>{
      ut.insertAdjacentHTML("beforeend",
        `<tr><td>${u.fingerprint_ID}</td><td>${u.name}</td>
         <td style="text-align:right"><button class="del" onclick="delUser(${u.fingerprint_ID})">delete</button></td></tr>`);
    });

    // log
    const lt = $("#log"); lt.innerHTML = "";
    punches.rows.forEach(r=>{
      const cls = r.action === "clock_in" ? "in" : "out";
      const label = r.action === "clock_in" ? "Clock In" : "Clock Out";
      lt.insertAdjacentHTML("beforeend",
        `<tr><td class="muted">${fmt(r.timestamp_iso)}</td><td>${r.name}</td>
         <td class="muted">${r.fingerprint_ID}</td>
         <td><span class="tag ${cls}">${label}</span></td>
         <td class="muted">${r.device_id}</td></tr>`);
    });
    $("#log_empty").style.display = punches.rows.length ? "none":"block";
  }catch(e){
    $("#livedot").classList.remove("live");
    $("#livetxt").textContent = "offline";
    $("#livetxt").className = "muted";
  }
}

$("#userForm").addEventListener("submit", async ev=>{
  ev.preventDefault();
  const fid = $("#fid").value, name = $("#name").value.trim();
  if(!fid || !name) return;
  await fetch("/api/users", {method:"POST",
    headers:{"Content-Type":"application/json"},
    body: JSON.stringify({fingerprint_ID:Number(fid), name})});
  $("#fid").value = ""; $("#name").value = "";
  refresh();
});

async function delUser(fid){
  if(!confirm("Delete user ID "+fid+"?")) return;
  await fetch("/api/users/"+fid, {method:"DELETE"});
  refresh();
}

refresh();
setInterval(refresh, 3000);
</script>
</body>
</html>
"""


if __name__ == "__main__":
    _ensure_csv()
    _ensure_users()
    print(f"[backend] attendance log : {CSV_PATH}")
    print(f"[backend] users registry : {USERS_PATH}")
    print(f"[backend] dashboard       : http://{HOST}:{PORT}/")
    app.run(host=HOST, port=PORT, threaded=True)
