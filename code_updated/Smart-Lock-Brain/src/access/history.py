"""SQLite access history logger for FR-06 (Face, RFID, and Exit Button events).

Records every access attempt on the Jetson Nano with local ISO-8601 timestamp,
user name, authentication method, optional RFID UID, and decision.
Python 3.6+ compatible.
"""
from contextlib import closing
from datetime import datetime
import os
import sqlite3

VALID_METHODS = ("FACE", "RFID", "EXIT_BTN")
VALID_DECISIONS = ("AUTHORIZED", "DENIED")


class AccessHistory(object):
    """Persistent SQLite log for smart lock access events."""

    def __init__(self, db_path="data/access_history.db"):
        self.db_path = os.path.expanduser(str(db_path))
        self._init_db()

    def _init_db(self):
        parent = os.path.dirname(self.db_path)
        if parent and not os.path.exists(parent):
            os.makedirs(parent)
        with closing(sqlite3.connect(self.db_path)) as conn:
            with conn:
                conn.execute(
                    """
                    CREATE TABLE IF NOT EXISTS access_history (
                        id INTEGER PRIMARY KEY AUTOINCREMENT,
                        timestamp TEXT NOT NULL,
                        user_name TEXT NOT NULL,
                        method TEXT NOT NULL CHECK (method IN ('FACE', 'RFID', 'EXIT_BTN')),
                        uid TEXT,
                        decision TEXT NOT NULL CHECK (decision IN ('AUTHORIZED', 'DENIED'))
                    )
                    """
                )

    def record(self, user_name, method, decision, uid=None):
        """Insert one access event and return its row id."""
        if method not in VALID_METHODS:
            raise ValueError("Invalid method: {!r}".format(method))
        if decision not in VALID_DECISIONS:
            raise ValueError("Invalid decision: {!r}".format(decision))

        timestamp = datetime.now().astimezone().replace(microsecond=0).isoformat()
        with closing(sqlite3.connect(self.db_path)) as conn:
            with conn:
                cur = conn.execute(
                    """
                    INSERT INTO access_history (timestamp, user_name, method, uid, decision)
                    VALUES (?, ?, ?, ?, ?)
                    """,
                    (timestamp, user_name or "unknown", method, uid, decision),
                )
                return cur.lastrowid

    def recent(self, limit=20):
        """Return up to `limit` most recent records as tuples."""
        with closing(sqlite3.connect(self.db_path)) as conn:
            return conn.execute(
                """
                SELECT id, timestamp, user_name, method, uid, decision
                FROM access_history
                ORDER BY id DESC
                LIMIT ?
                """,
                (int(limit),),
            ).fetchall()

    def count(self):
        """Return total number of recorded events."""
        with closing(sqlite3.connect(self.db_path)) as conn:
            return conn.execute("SELECT COUNT(*) FROM access_history").fetchone()[0]
