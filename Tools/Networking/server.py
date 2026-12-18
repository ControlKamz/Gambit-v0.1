import asyncio
import json
import os
import secrets
import string
import uuid
from pathlib import Path

from aiohttp import web, WSMsgType

ROOT = Path(__file__).resolve().parents[2]
WEB_ROOT = ROOT / "build-web"

REGION = os.environ.get("GAMBIT_REGION", "Region not configured")
MAX_PLAYERS = 8

rooms = {}
connections = {}


def make_code():
    alphabet = string.ascii_uppercase + string.digits
    while True:
        code = "".join(secrets.choice(alphabet) for _ in range(6))
        if code not in rooms:
            return code


async def send(ws, data):
    if not ws.closed:
        await ws.send_json(data)


def room_roster(code):
    room = rooms.get(code)
    if not room:
        return []

    roster = [{
        "id": "host",
        "name": "Host",
        "role": "host"
    }]

    for peer_id, peer in room["players"].items():
        roster.append({
            "id": peer_id,
            "name": peer.get("name", "Player"),
            "role": "player"
        })

    return roster


async def broadcast_roster(code):
    room = rooms.get(code)
    if not room:
        return

    roster = room_roster(code)
    message = {
        "type": "roster",
        "players": roster,
        "count": len(roster),
        "max_players": MAX_PLAYERS
    }

    recipients = [room["host"]]
    recipients.extend(
        peer["ws"] for peer in room["players"].values()
    )

    for recipient in recipients:
        await send(recipient, message)


async def broadcast_chat(code, sender, message):
    room = rooms.get(code)
    if not room:
        return

    info = connections.get(sender)
    if not info:
        return

    sender_id = info.get("peer_id", "host")
    sender_name = "Host"

    if info["role"] == "player":
        sender_name = room["players"].get(
            sender_id, {}
        ).get("name", "Player")

    payload = {
        "type": "chat",
        "from": sender_id,
        "name": sender_name,
        "message": message
    }

    recipients = [room["host"]]
    recipients.extend(
        peer["ws"] for peer in room["players"].values()
    )

    for recipient in recipients:
        await send(recipient, payload)


async def remove_player(ws):
    info = connections.pop(ws, None)
    if not info:
        return

    code = info["room"]
    room = rooms.get(code)
    if not room:
        return

    if info["role"] == "host":
        for peer in list(room["players"].values()):
            await send(peer["ws"], {
                "type": "host_left",
                "message": "The host ended the session."
            })
            connections.pop(peer["ws"], None)

        rooms.pop(code, None)
        print("Room closed:", code)

    else:
        peer_id = info["peer_id"]
        room["players"].pop(peer_id, None)

        await send(room["host"], {
            "type": "peer_left",
            "peer_id": peer_id
        })

        print("Player left:", peer_id, "room:", code)

        await broadcast_roster(code)


async def websocket_handler(request):
    ws = web.WebSocketResponse(heartbeat=25)
    await ws.prepare(request)

    print("WebSocket connected")

    try:
        async for message in ws:
            if message.type != WSMsgType.TEXT:
                continue

            try:
                data = json.loads(message.data)
            except json.JSONDecodeError:
                await send(ws, {"type": "error", "message": "Invalid JSON"})
                continue

            action = data.get("type")

            if action == "create":
                if ws in connections:
                    await send(ws, {"type": "error", "message": "Already in a room"})
                    continue

                code = make_code()
                rooms[code] = {
                    "host": ws,
                    "players": {},
                    "created_at": asyncio.get_running_loop().time()
                }

                connections[ws] = {
                    "room": code,
                    "role": "host"
                }

                await send(ws, {
                    "type": "created",
                    "code": code,
                    "region": REGION,
                    "max_players": MAX_PLAYERS
                })

                await broadcast_roster(code)
                print("Room created:", code)

            elif action == "join":
                if ws in connections:
                    await send(ws, {"type": "error", "message": "Already in a room"})
                    continue

                code = str(data.get("code", "")).strip().upper()
                room = rooms.get(code)

                if not room:
                    await send(ws, {"type": "error", "message": "Room not found"})
                    continue

                if len(room["players"]) >= MAX_PLAYERS - 1:
                    await send(ws, {"type": "error", "message": "Room is full"})
                    continue

                peer_id = uuid.uuid4().hex[:12]

                player_name = str(data.get("name", "Player")).strip()
                player_name = player_name[:20] or "Player"

                room["players"][peer_id] = {
                    "ws": ws,
                    "name": player_name
                }

                connections[ws] = {
                    "room": code,
                    "role": "player",
                    "peer_id": peer_id
                }

                await send(ws, {
                    "type": "joined",
                    "code": code,
                    "peer_id": peer_id,
                    "region": REGION
                })

                await send(room["host"], {
                    "type": "peer_joined",
                    "peer_id": peer_id
                })

                await broadcast_roster(code)
                print("Player joined:", peer_id, "room:", code)

            elif action == "chat":
                info = connections.get(ws)
                if not info:
                    await send(ws, {
                        "type": "error",
                        "message": "Join a room before sending chat."
                    })
                    continue

                message_text = str(data.get("message", "")).strip()
                if not message_text:
                    continue

                if len(message_text) > 500:
                    message_text = message_text[:500]

                await broadcast_chat(
                    info["room"],
                    ws,
                    message_text
                )

            elif action == "signal":
                info = connections.get(ws)
                if not info:
                    await send(ws, {"type": "error", "message": "Not in a room"})
                    continue

                room = rooms.get(info["room"])
                if not room:
                    await send(ws, {"type": "error", "message": "Room closed"})
                    continue

                target = data.get("to")

                if info["role"] == "host":
                    peer = room["players"].get(target)
                    target_ws = peer["ws"] if peer else None
                else:
                    target_ws = room["host"]

                if not target_ws:
                    await send(ws, {"type": "error", "message": "Player disconnected"})
                    continue

                await send(target_ws, {
                    "type": "signal",
                    "from": info.get("peer_id", "host"),
                    "data": data.get("data")
                })

            elif action == "leave":
                await remove_player(ws)
                await send(ws, {"type": "left"})

            elif action == "ping":
                await send(ws, {"type": "pong"})

            else:
                await send(ws, {
                    "type": "error",
                    "message": "Unknown action"
                })

    finally:
        await remove_player(ws)
        print("WebSocket disconnected")

    return ws


async def serve_game(request):
    requested = request.match_info.get("path", "") or "gambit.html"
    target = (WEB_ROOT / requested).resolve()

    if target != WEB_ROOT and WEB_ROOT not in target.parents:
        raise web.HTTPForbidden()

    if not target.is_file():
        raise web.HTTPNotFound()

    return web.FileResponse(target)


def main():
    if not WEB_ROOT.is_dir():
        raise SystemExit("ERROR: build-web directory not found. Build GAMBIT first.")

    app = web.Application()
    app.router.add_get("/ws", websocket_handler)
    app.router.add_get("/{path:.*}", serve_game)

    print("================================")
    print(" GAMBIT MULTIPLAYER SERVER")
    print("================================")
    print("Web game:", WEB_ROOT)
    print("WebSocket: /ws")
    print("Region:", REGION)
    print("Maximum players:", MAX_PLAYERS)
    print("Listening on port 2013")

    web.run_app(app, host="0.0.0.0", port=2013)


if __name__ == "__main__":
    main()
