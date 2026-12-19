#!/usr/bin/env python3
"""Build a readable Markdown transcript of the current Tejas session.

Reads OpenCode's v2 message store (`session_message`), which keeps every turn
including assistant text. `opencode session export` omits assistant text parts,
so this is the reliable way to capture the conversation.
"""
import datetime
import json
import os
import sqlite3

SESSION_ID = "ses_09e89a56affembNxUzR0cg6FHk"
DB = os.path.expanduser("~/.local/share/opencode/opencode.db")
OUT = "/Users/adithya/Tejas-Robot/docs/SESSION_TRANSCRIPT.md"

TEXT_ONLY = {"text"}

con = sqlite3.connect(f"file:{DB}?mode=ro", uri=True)
cur = con.cursor()

title = (cur.execute(
    "SELECT title FROM session_v2 WHERE id = ?", (SESSION_ID,)
).fetchone() or ["Tejas session"])[0]

rows = cur.execute(
    """
    SELECT type, seq, time_created, data
      FROM session_message
     WHERE session_id = ?
     ORDER BY seq
    """,
    (SESSION_ID,),
).fetchall()

con.close()


def text_of(msg_type, data):
    """Return the human-visible text of a message."""
    try:
        blob = json.loads(data)
    except Exception:
        return ""

    if msg_type in ("user", "system", "synthetic"):
        if isinstance(blob.get("text"), str):
            return blob["text"]
        content = blob.get("content") or []
        return "\n".join(
            c.get("text", "") for c in content if isinstance(c, dict) and c.get("type") == "text"
        ).strip()

    if msg_type == "assistant":
        content = blob.get("content") or []
        return "\n".join(
            c.get("text", "") for c in content if isinstance(c, dict) and c.get("type") == "text"
        ).strip()

    return ""


turns = []
compactions = []
for msg_type, seq, ts, data in rows:
    if msg_type == "compaction":
        compactions.append(ts)
        continue
    if msg_type not in ("user", "assistant"):
        continue
    txt = text_of(msg_type, data).strip()
    if txt:
        turns.append((msg_type, ts, txt))

first = turns[0][1] / 1000 if turns else 0
last = turns[-1][1] / 1000 if turns else 0
fmt = "%d %b %Y"

n_user = sum(1 for t in turns if t[0] == "user")
n_asst = sum(1 for t in turns if t[0] == "assistant")

out = [
    "# Tejas — Design Session Transcript\n",
    f"**Session ID:** `{SESSION_ID}`  ",
    f"**Title:** {title}  ",
    f"**Period:** {datetime.datetime.fromtimestamp(first):{fmt}} – "
    f"{datetime.datetime.fromtimestamp(last):{fmt}}  ",
    f"**Turns:** {len(turns)} ({n_user} user, {n_asst} assistant)  ",
    f"**Compactions:** {len(compactions)} (context summaries mid-session)  ",
    "**Source:** OpenCode session store — text only, tool calls omitted\n",
    "> Working record of the design decisions behind Tejas Phase 1. Every user message "
    "and assistant reply is kept in full; tool output is omitted. Use this to recover the "
    "reasoning behind any decision in the repository, or to onboard a team member.\n",
]

last_day = None
day_count = 0
for role, ts, text in turns:
    dt = datetime.datetime.fromtimestamp(ts / 1000)
    if last_day != dt.date():
        last_day = dt.date()
        if day_count:
            out.append("\n---\n")
        out.append(f"\n## {dt.strftime('%A, %d %B %Y')}\n")
        day_count += 1
    stamp = dt.strftime("%H:%M")
    who = "User" if role == "user" else "Tejas"
    icon = "👤" if role == "user" else "🤖"
    out.append(f"\n### {icon} {who} — {stamp}\n")
    out.append(text + "\n")

with open(OUT, "w") as f:
    f.write("\n".join(out))

print(f"wrote {OUT}")
print(f"{len(turns)} turns ({n_user} user / {n_asst} assistant), "
      f"{os.path.getsize(OUT)/1024:.0f} KB")
