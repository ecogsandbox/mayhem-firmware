# Firefly Phase 2 — Locate (RSSI proximity) — bite-sized plan

Goal: a Locate view that tunes to a selected suspect, reads channel power at a
fast refresh, and shows a large dB meter, a scrolling history graph, and an
optional tone that rises with signal — so an operator can home in on a device by
signal strength. **RSSI proximity, operator-aimed. Not a bearing** (UI copy must
say so, per the hard constraints).

Reuse: **Level** / **Detector** acquisition (`ChannelStatistics` via
`on_statistics_update`), and the audio-tone API. See the study report.
Build-verified only (no HackRF); field acceptance (reading rises as you approach
a planted transmitter) is a deferred human gate.

## Pure logic (framework-free, host-tested)
- **P2.1 `firefly_locate`** helper module:
  - `power_to_tone_hz(dbm, cfg)` — map a dBm reading to an audio tone frequency
    that rises monotonically with signal (clamp to [floor,ceil] dBm → [lo,hi] Hz).
  - a small signal smoother: EMA or moving-average over the last N readings
    (`SignalSmoother` with `push(dbm)` / `value()`), so the meter/tone aren't jumpy.
  - optional peak-hold / running max for the meter's "best so far" marker.
  All 64-bit/int-clean, no framework headers, doctest-covered.

## Device glue (build-verified)
- **P2.2 `ui_firefly_locate`** view:
  - ctor takes a target frequency (rf::Frequency). Set up RX for single-channel
    power like Level (RxRadioState, receiver_model rate/bandwidth, run_image,
    enable), register the `ChannelStatistics` handler.
  - On each stat: convert to dBm (reuse Level's mapping), push through
    `SignalSmoother`, update: a large numeric dB readout, a scrolling history
    graph (reuse an existing graph widget if one exists; else draw a simple
    column history), and (if tone enabled) emit a tone via the audio API at
    `power_to_tone_hz(...)`.
  - Controls: a tone on/off toggle, and (later) a "re-tune / nudge frequency"
    field. A clear "RSSI proximity — not a bearing" label.
  - Clean teardown (stop audio, disable receiver, reset sample rate if needed).
- **P2.3 wiring:** make a suspect in the Sweep view openable in Locate
  (select a suspect row → `nav.push<FireflyLocateView>(freq)`), and/or a manual
  frequency entry point from the home.

## Constraints
- Receive-only. Single channel, RSSI only — no bearing/AoA anywhere in code or copy.
- Pure logic stays framework-free and host-tested; only the view touches the framework.

## Acceptance (deferred to hardware)
With a directional antenna, the reading rises smoothly as you approach a planted
transmitter and falls as you retreat; the tone pitch tracks it.
