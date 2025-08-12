1 — Project goals & constraints (short)
Goal: Local-network (and optional remote-relay) app to share keyboard & mouse between Windows ↔ macOS, bi-directional, secure, low-latency, multi-monitor aware.

Must-have: Low latency for mouse (< 20ms typical), reliable keyboard events, encrypted transport, discovery on LAN, easy pairing, cross-platform installers.

Nice-to-have / advanced: Clipboard sync, file transfer, multi-host, NAT traversal / relay, per-app input blocking, pointer acceleration smoothing, smartphone companion.

Non-goal: Remote control of other devices without user consent; cloud-only operation (local-first).

2 — High-level architecture (component summary)
Discovery — mDNS / Bonjour for LAN auto-discovery; manual IP entry fallback.

Session & Pairing — Secure mutual authentication (QR or PIN) + ECDHE to derive session keys.

Transport

UDP channel for continuous mouse movement (low latency, lossy, with sequence numbers).

TCP (or TLS-over-TCP) for keyboard, control messages, clipboard, file transfer, and reliable events.

Serialization — Protocol Buffers (.proto) for structured messages; optional binary custom framing for UDP micro-packets.

Input Stack

Capture: local low-level hooks for capturing local keyboard/mouse if hosting.

Inject: platform-specific input injection APIs to synthesize input on target machine.

UI — Qt app with device list, pairing, settings, hotkeys, advanced features.

Daemon/Service — Optional background service (system tray/menubar) with auto-start.

Optional relay — Cloud server for NAT traversal/remote access using TURN/STUN or relay server.

Security — ECDHE + AES-GCM, mutual authentication, pinning, local-only mode, telemetry opt-in.

3 — Protocol overview (hand this to network agents)
Message types (Protobuf concept)
SessionHandshake { client_id, proto_version, capabilities }

SessionAccept { server_id, certificate_info }

Event (oneof): MouseEvent, MouseButtonEvent, KeyboardEvent, ClipboardEvent, FileChunk, ControlMsg

Heartbeat / Ping / Pong

SwitchRole / TakeControl / ReleaseControl

Ack { seq, msg_type }

MouseEvent
sequence:uint64

mode: {ABSOLUTE, RELATIVE}

x:int32, y:int32 (absolute if ABSOLUTE)

dx:int16, dy:int16 (if RELATIVE)

timestamp:uint64 (monotonic)

KeyboardEvent
sequence:uint64

key_code:uint32 (hardware scancode)

key_state: {DOWN, UP}

modifiers:uint8

timestamp:uint64

Framing
All TCP messages: length-prefix (4 bytes) + protobuf payload (binary).

UDP packets: small binary framing: [magic 2b][version 1b][type 1b][seq 8b][payload...]

Transport rules
Mouse updates use UDP: send at 60–200Hz depending on motion; include seq numbers; receivers drop stale frames.

Keyboard events go over TCP/TLS, delivered reliably & ordered.

Critical control messages always over TCP.

Keepalive: every 2s ping if no traffic; timeout default 10s.

4 — Performance & metrics targets
Mouse perceived latency <= 25ms (network RTT + processing).

Keyboard latency <= 50ms reliably.

Packet loss tolerance: <5% without noticeable cursor jitter.

CPU use: <3% on idle; <5% under load for typical modern CPU.

Memory: <100MB.

Add per-session perf logs for measurements (timestamps at capture & injection).

5 — File & folder structure (exact — hand this to agents)
bash
Copy
Edit
remote-input/
├─ README.md
├─ LICENSE (MIT or Apache-2.0)
├─ CMakeLists.txt
├─ third_party/
│  ├─ protobuf/
│  ├─ boost/
│  └─ (vcpkg/manifest.json or conanfile)
├─ docs/
│  ├─ ARCHITECTURE.md
│  ├─ PROTOCOL.md
│  ├─ SECURITY.md
│  └─ USER_GUIDES.md
├─ src/
│  ├─ CMakeLists.txt
│  ├─ common/
│  │  ├─ logger.h/.cpp
│  │  ├─ util.h/.cpp
│  │  ├─ config.h/.cpp
│  │  └─ time.h/.cpp
│  ├─ protocol/
│  │  ├─ proto/
│  │  │  └─ remote_input.proto
│  │  ├─ serializer.h/.cpp
│  │  └─ framing.h/.cpp
│  ├─ network/
│  │  ├─ transport.h/.cpp        # abstracts TCP/TLS and UDP channels
│  │  ├─ udp_channel.h/.cpp
│  │  └─ tcp_channel.h/.cpp
│  ├─ session/
│  │  ├─ session_manager.h/.cpp
│  │  ├─ pairing.h/.cpp
│  │  └─ auth_ecc.h/.cpp
│  ├─ input/
│  │  ├─ input_event.h
│  │  ├─ input_capture/
│  │  │  ├─ win/ (Windows capture implementation)
│  │  │  │  ├─ win_input_capture.h/.cpp
│  │  │  │  └─ win_helpers.h/.cpp
│  │  │  └─ mac/ (macOS capture implementation)
│  │  │     ├─ mac_input_capture.mm/.mm
│  │  │     └─ mac_helpers.h/.mm
│  │  ├─ input_inject/
│  │  │  ├─ win/ (Windows injection)
│  │  │  │  ├─ win_input_inject.h/.cpp
│  │  │  └─ mac/ (macOS injection)
│  │  │     ├─ mac_input_inject.mm/.mm
│  │  │     └─ mac_helpers.h/.mm
│  │  └─ filters.h/.cpp
│  ├─ app/
│  │  ├─ main.cpp (platform-agnostic bootstrap)
│  │  └─ app_controller.h/.cpp
│  └─ ui/
│     ├─ qt/
│     │  ├─ CMakeLists.txt
│     │  ├─ mainwindow.ui (Qt Designer .ui)
│     │  ├─ mainwindow.h/.cpp
│     │  ├─ device_list_model.h/.cpp
│     │  └─ settings_dialog.h/.cpp
│     └─ tray/ (system tray / menubar integration)
├─ tools/
│  ├─ latency_tester/
│  │  ├─ CMakeLists.txt
│  │  └─ tester.cpp
│  └─ generate_proto.sh
├─ tests/
│  ├─ unit/
│  ├─ integration/
│  └─ perf/
├─ scripts/
│  ├─ build_windows.bat
│  ├─ build_macos.sh
│  └─ release_package.sh
├─ ci/
│  ├─ github-actions/
│  │  ├─ build.yml
│  │  └─ release.yml
└─ packaging/
   ├─ windows/ (NSIS scripts)
   └─ macos/ (pkgbuild, notarize scripts)
6 — Per-file / per-module responsibilities (detailed)
src/protocol/proto/remote_input.proto

Define protobuf messages exactly as in Protocol section.

Include enums for client capabilities, platform, etc.

src/network/transport.h/.cpp

Abstract class Transport with methods: connect(), send(), recv(), close().

Implement TcpTransport (TLS support) and UdpTransport (non-TLS).

Use Boost.Asio or QtNetwork. Expose non-blocking async API + thread-safe queues.

src/session/pairing.h/.cpp

Implement pairing flow: generate ephemeral ECDSA keypair, show QR or PIN to pair, perform signed challenge-response and derive symmetric key (ECDHE -> AES-GCM).

Persist device public keys in local store (encrypted).

src/input/input_capture/win/win_input_capture.h/.cpp

Use SetWindowsHookEx(WH_MOUSE_LL) and WH_KEYBOARD_LL to capture local input. Forward normalized InputEvent objects to session manager.

Provide opt-out and filter options.

src/input/input_inject/mac/mac_input_inject.mm

Use CGEventCreateMouseEvent, CGEventCreateKeyboardEvent and CGEventPost to inject events.

Ensure the app checks AXIsProcessTrustedWithOptions and prompts the user to grant accessibility permissions with clear instructions (document in USER_GUIDES.md).

src/ui/qt/mainwindow.h/.cpp

Device discovery pane showing devices found via mDNS; connect button; settings (bind hotkeys, sensitivity); logs view.

tools/latency_tester/

Program runs local server & client to measure capture->network->inject round-trip times; produce CSV and graphs.

tests/integration/

Tests like connect_pair_unpair, mouse_move_sequence_loss, keyboard_ordering, file_transfer_resume.

7 — Build system & dependencies
CMake (single top-level CMakeLists).

Dependencies via vcpkg or conan: protobuf, boost-asio (or QtNetwork), OpenSSL (or mbedTLS), Qt6 (for GUI), libavahi/Bonjour library for discovery.

Use C++17 or C++20.

Provide vcpkg.json or conanfile.txt.

CI:

GitHub Actions matrix builds: windows-latest, macos-latest.

Steps: checkout, cache deps, build, run unit tests, package artifacts.

Release:

Windows: build portable .exe + NSIS installer signed with code-signing cert.

macOS: build .app, notarize via xcrun altool (requires Apple Developer credentials), create .dmg.

8 — Security design (detailed)
Pairing: Out-of-band PIN or QR code displayed on host, typed into client (or scan via phone) — ephemeral tokens.

Handshake: Use ECDHE (curve25519) to derive session AES-256-GCM keys. Use HMAC for message integrity if AES-GCM not available.

Certificate pinning: Store host pubkey fingerprint at pairing time (prevent MITM).

Local-only mode: no cloud contact, disable relay.

Permissions: Document and guide user for Accessibility on macOS; Windows request as necessary.

Logging/Telemetry: Default off. If enabled, anonymize, opt-in, and allow export & deletion.

9 — Testing strategy
Unit tests: For serializer, framing, session manager logic (mock transports).

Integration tests: Start host & client in VM(s) or container; run automated mouse/keyboard scenarios; verify order & packet loss handling.

Perf tests: Use latency_tester measuring timestamps at capture and injection. Run varying packet loss/emulated latency.

Security tests: Validate handshake, replay resistance, fuzz protobuf messages.

Manual QA checklist: macOS accessibility prompts, Windows UAC, edge-to-edge cursor crossing, multi-monitor setups, user notifications.

10 — Advanced features (design + tasks)
Auto-switch on cursor leaving screen — map virtual edges; config per monitor.

Task: implement EdgeManager + mapping table; provide UI map.

Clipboard sync — incremental updates, size limit, compress with zlib.

File transfer — chunking with resume (TCP), verify with SHA-256.

Relay & NAT traversal — implement STUN/TURN support or custom relay server with TLS; implement ICE-like candidate exchange.

Per-application blocking — filter events based on active window on target.

Gesture macros — record and playback macro sequences; UI to map to hotkeys.

Smoothing / interpolation — Kalman filter or exponential smoothing for mouse when packets lost.

Mobile remote control — expose small JSON-over-WebSocket API to accept input from mobile app.

11 — Agent work breakdown (granular tasks with acceptance criteria)
Phase 0 — Repo & infra

Agent A: Create repo, CMake skeleton, vcpkg manifest, README, license. (AC: cmake --build produces nothing-to-build but config OK)

Agent B: Setup GitHub Actions with matrix builds. (AC: CI runs and passes stub)

Phase 1 — Protocol & networking

Agent C: Implement .proto definitions + generator scripts. (AC: generated C++ proto compiles)

Agent D: Implement Transport abstraction + TCP/TLS channel. (AC: simple ping-pong over TLS)

Agent E: Implement UDP channel with framing & sequence numbers. (AC: send/receive UDP framed packets)

Phase 2 — Session & security

Agent F: Implement pairing flow (ECDHE) and session key derivation. (AC: two processes pair and open AES-GCM encrypted channel)

Agent G: Implement mDNS discovery (Bonjour). (AC: client lists host on LAN)

Phase 3 — Input capture/inject

Agent H (Windows): implement capture + inject (SendInput). (AC: local test harness sends event and local inject reproduces)

Agent I (macOS): implement capture + inject (Quartz). (AC: app prompts for accessibility; test harness reproduces)

Phase 4 — Application & UI

Agent J: Integrate session & input into app controller; basic connect UI in Qt. (AC: UI pairs and sends test mouse events)

Agent K: Implement system tray + settings + logs.

Phase 5 — Tests & perf

Agent L: Implement latency tester and perf scripts (AC: produce CSV with times)

Agent M: Create unit & integration tests (AC: tests pass on CI)

Phase 6 — Packaging & release

Agent N: NSIS script & DMG creation + code signing steps documented (AC: signed installers built)

Agent O: Write docs: user guide, privacy, security, developer onboarding.

Each task comes with a ticket template: description, estimated complexity, acceptance tests, owner.

12 — Example protobuf (small)
proto
Copy
Edit
syntax = "proto3";
package remote;

message Handshake {
  string client_id = 1;
  uint32 version = 2;
  repeated string capabilities = 3;
}

message MouseEvent {
  uint64 seq = 1;
  enum Mode { RELATIVE = 0; ABSOLUTE = 1; }
  Mode mode = 2;
  int32 x = 3;
  int32 y = 4;
  int16 dx = 5;
  int16 dy = 6;
  uint64 ts = 7;
}

message KeyboardEvent {
  uint64 seq = 1;
  uint32 scancode = 2;
  bool down = 3;
  uint32 modifiers = 4;
  uint64 ts = 5;
}

message Envelope {
  oneof payload {
    Handshake handshake = 1;
    MouseEvent mouse = 2;
    KeyboardEvent key = 3;
    bytes blob = 10;
  }
}
13 — Delivery & acceptance criteria (overall)
Repo with buildable skeleton and CI.

End-to-end demo: Host (Windows) + Client (macOS) on same LAN; mouse control from Windows to Mac and keyboard events echo on Mac. Must include step-by-step run instructions.

Performance report (latency CSV + explanation).

User docs for granting OS permissions & for pairing.

Packaging scripts for Windows & macOS.