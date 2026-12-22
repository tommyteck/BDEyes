// =====================================================================
//  BD Eyes - WebPage.h
//  Single-page web UI. Look, feel and common controls are shared with
//  DMXinator: same stylesheet, same card order (Live output, Network,
//  Content, Input, Matrix Display, RTA Spectrum, Tools), same settings form with
//  Save / Discard bar, reboot banner, Tools and one-card-open accordion.
//  Images are decoded, scaled and converted to the .tti format in the
//  browser, then uploaded to the ESP32.
//  By TomTek Designs
// =====================================================================
#pragma once
#include <Arduino.h>

static const char WEB_PAGE_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>BD Eyes</title>
<style>
:root {
  --background: #0d0e10;
  --panel: #16181c;
  --panel-raised: #1d2025;
  --line: #2a2e35;
  --text: #e8e6e1;
  --muted: #8b8f98;
  --faint: #5b606a;
  --accent: #ffb020;
  --accent-soft: rgba(255, 176, 32, 0.14);
  --good: #3ddc84;
  --warn: #ff9f1c;
  --bad: #ff5a5f;
  --info: #4da3ff;
  --dots: #1a1c20;
  --header-bg: rgba(13, 14, 16, 0.92);
  --field: #0f1013;
  --field-border: #30343c;
  --strip-bg: #08090a;
  --strip-border: #23262b;
  --pixel-off: #1b1d21;
  --button-border: #343944;
  --button-hover-bg: #23272d;
  --button-hover-border: #4a505c;
  --accent-hover: #ffc04d;
  --on-accent: #1a1200;
  --popover: #23262c;
  --popover-border: #3a3f48;
  --track: #30343c;
  --knob: #c9c9c9;
  --quiet-fill: #1d2025;
  --dashed: #3a3f48;
  --shadow: rgba(0, 0, 0, .5);
  --overlay: rgba(5, 6, 7, .82);
  --good-line: rgba(61, 220, 132, .35);
  --warn-tint: rgba(255, 159, 28, .1);
  --warn-line: rgba(255, 159, 28, .35);
  --bad-line: rgba(255, 90, 95, .4);
  --bad-tint: rgba(255, 90, 95, .12);
  color-scheme: dark;
  --radius: 10px;
  --mono: ui-monospace, "SF Mono", Menlo, Consolas, "Liberation Mono", monospace;
  --sans: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, "Helvetica Neue", Arial, sans-serif;
}
/* Light theme: the LED strip preview sits on the panel grey, like the tiles */
html[data-theme="light"] {
  --background: #f2f1ee;
  --panel: #ffffff;
  --panel-raised: #f6f5f2;
  --line: #dcdad4;
  --text: #1d1f23;
  --muted: #646872;
  --faint: #9a9ea6;
  --accent: #e39400;
  --accent-soft: rgba(227, 148, 0, 0.14);
  --good: #17964f;
  --warn: #c56a00;
  --bad: #d33a3f;
  --info: #2b7fd8;
  --dots: #dddbd5;
  --header-bg: rgba(242, 241, 238, 0.92);
  --field: #fbfaf8;
  --field-border: #cfccc5;
  --strip-bg: #f6f5f2;
  --strip-border: #dcdad4;
  --pixel-off: #e2e0db;
  --button-border: #d3d0c9;
  --button-hover-bg: #ecebe7;
  --button-hover-border: #b9b6ae;
  --accent-hover: #f0a516;
  --on-accent: #1a1200;
  --popover: #ffffff;
  --popover-border: #d6d3cc;
  --track: #cfccc5;
  --knob: #ffffff;
  --quiet-fill: #ebe9e4;
  --dashed: #c4c1ba;
  --shadow: rgba(40, 36, 28, .18);
  --overlay: rgba(242, 241, 238, .85);
  --good-line: rgba(23, 150, 79, .4);
  --warn-tint: rgba(197, 106, 0, .08);
  --warn-line: rgba(197, 106, 0, .35);
  --bad-line: rgba(211, 58, 63, .4);
  --bad-tint: rgba(211, 58, 63, .08);
  color-scheme: light;
}
* { box-sizing: border-box; }
html { scroll-behavior: smooth; scroll-padding-top: 64px; }
body {
  margin: 0; background: var(--background); color: var(--text); font: 14px/1.45 var(--sans);
  background-image: radial-gradient(circle at 1px 1px, var(--dots) 1px, transparent 0);
  background-size: 22px 22px;
}
a { color: var(--accent); }
.top {
  position: sticky; top: 0; z-index: 20; display: flex; align-items: center; gap: 16px;
  padding: 10px 20px; background: var(--header-bg); backdrop-filter: blur(8px);
  border-bottom: 1px solid var(--line);
}
.brand { display: flex; align-items: center; gap: 10px; min-width: 0; }
.brand-dot { width: 14px; height: 14px; border-radius: 50%; background: var(--faint); box-shadow: 0 0 0 3px var(--quiet-fill); flex: none; transition: background .2s, box-shadow .2s; }
.brand h1 { margin: 0; font-size: 16px; font-weight: 650; letter-spacing: .2px; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
.brand h1 .byline { color: var(--muted); font-weight: 500; }
.brand small { color: var(--muted); font-family: var(--mono); font-size: 12px; }
nav { display: flex; gap: 2px; margin-left: auto; overflow-x: auto; scrollbar-width: none; }
nav a { color: var(--muted); text-decoration: none; padding: 6px 10px; border-radius: 6px; font-size: 13px; white-space: nowrap; }
nav a:hover { color: var(--text); background: var(--panel-raised); }
.login-level { font-size: 12px; color: var(--muted); white-space: nowrap; }
.login-level b { color: var(--text); font-weight: 600; }
.login-level .open { color: var(--warn); }
.theme-switch { display: inline-flex; gap: 2px; padding: 2px; border: 1px solid var(--line); border-radius: 99px; flex: none; }
.theme-switch button { min-width: 0; padding: 3px 8px; border: none; border-radius: 99px; background: transparent; color: var(--muted); font: 600 11.5px var(--sans); }
.theme-switch button:hover { background: var(--panel-raised); color: var(--text); border: none; }
.theme-switch button.active { background: var(--accent); color: var(--on-accent); }
.connection { font-family: var(--mono); font-size: 12px; padding: 3px 8px; border-radius: 99px; border: 1px solid var(--line); color: var(--muted); white-space: nowrap; }
.connection.online { color: var(--good); border-color: var(--good-line); }
.connection.offline { color: var(--bad); border-color: var(--bad-line); }
main { max-width: 1080px; margin: 0 auto; padding: 20px 20px 120px; }

.live { background: var(--panel); border: 1px solid var(--line); border-radius: 14px; padding: 18px; margin-bottom: 18px; }
.live-head { display: flex; align-items: center; justify-content: space-between; gap: 12px; margin-bottom: 14px; flex-wrap: wrap; }
.live-head h2 { margin: 0; font-size: 13px; text-transform: uppercase; letter-spacing: 1.4px; color: var(--muted); font-weight: 600; }
.mode-pill { font-family: var(--mono); font-size: 12px; padding: 4px 10px; border-radius: 99px; background: var(--accent-soft); color: var(--accent); }
.strip-frame { background: var(--strip-bg); border: 1px solid var(--strip-border); border-radius: 10px; padding: 16px 14px; overflow: hidden; }
.strip { display: flex; flex-wrap: wrap; gap: 6px; justify-content: center; align-items: center; min-height: 22px; }
.pixel { flex: 1 1 0; max-width: 26px; min-width: 6px; aspect-ratio: 1; border-radius: 50%; background: var(--pixel-off); transition: background-color 80ms linear, box-shadow 80ms linear; }
.strip.dense { gap: 4px; }
/* Light theme: a faint ring so white and pale LEDs still stand out on the light grey */
html[data-theme="light"] .pixel { outline: 1px solid rgba(0, 0, 0, 0.10); outline-offset: -1px; }
.strip.dense .pixel { flex: none; width: 9px; height: 9px; }
.strip-legend { display: flex; justify-content: space-between; margin-top: 10px; color: var(--faint); font-family: var(--mono); font-size: 11px; }
.output-row { display: flex; gap: 10px; align-items: stretch; }
.strip-main { flex: 1 1 auto; min-width: 0; }
.onboard-frame { flex: none; display: flex; flex-direction: column; align-items: center; justify-content: space-between; padding: 16px 16px; }
.onboard-frame .pixel { flex: none; width: 26px; max-width: none; }
.onboard-frame .strip-legend { justify-content: center; }
.pattern-status { display: flex; align-items: center; gap: 8px; color: var(--faint); font-size: 11px; text-transform: uppercase; letter-spacing: 1.2px; font-weight: 600; }
.mode-pill.off { background: var(--quiet-fill); color: var(--muted); }
.input-warning { margin-top: 12px; padding: 10px 14px; border-radius: 8px; background: var(--warn-tint); border: 1px solid var(--warn-line); color: var(--warn); font-size: 13.5px; }
.input-warning::before { content: "⚠  "; }
.tiles { display: grid; grid-template-columns: repeat(auto-fit, minmax(145px, 1fr)); gap: 10px; margin-top: 14px; }
.tile { background: var(--panel-raised); border: 1px solid var(--line); border-radius: var(--radius); padding: 12px 14px; min-width: 0; }
.tile label { display: block; color: var(--muted); font-size: 11px; text-transform: uppercase; letter-spacing: 1.1px; margin-bottom: 4px; }
.tile .value { font-family: var(--mono); font-size: 20px; font-weight: 600; white-space: nowrap; overflow: hidden; }
.tile .sub { color: var(--muted); font-size: 12px; font-family: var(--mono); white-space: pre-line; overflow-wrap: anywhere; line-height: 1.45; }
.tile .sub.two-lines { white-space: pre-line; }
.tile svg { display: block; width: 100%; height: 28px; margin-top: 6px; }
.value.good { color: var(--good); } .value.warn { color: var(--warn); } .value.bad { color: var(--bad); }
.value.idle { color: var(--muted); }

.card { background: var(--panel); border: 1px solid var(--line); border-radius: 14px; margin-bottom: 18px; }
.card > header { display: flex; align-items: baseline; gap: 12px; padding: 16px 18px 0; }
.card > header h2 { margin: 0; font-size: 17px; font-weight: 650; }
.card > header p { margin: 0; color: var(--muted); font-size: 13px; }
/* Collapsible cards: click the header (or Enter / Space on it) to fold the card */
.card > header { cursor: pointer; user-select: none; border-radius: 14px; }
.card > header:focus-visible { outline: 2px solid var(--accent); outline-offset: -2px; }
.card > header .chevron { flex: none; align-self: center; width: 16px; height: 16px; color: var(--muted); transition: transform .15s; }
.card > header:hover .chevron, .card > header:hover h2 { color: var(--text); }
.card.collapsed > header { padding-bottom: 16px; }
.card.collapsed > header .chevron { transform: rotate(-90deg); }
.card.collapsed > :not(header) { display: none !important; }
.card .body { padding: 14px 18px 18px; }
.grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(230px, 1fr)); gap: 14px 18px; }
.field { display: flex; flex-direction: column; gap: 5px; min-width: 0; }
.field.wide { grid-column: 1 / -1; }
.address-row { grid-column: 1 / -1; display: grid; grid-template-columns: minmax(200px, 1fr) 2fr; gap: 14px 18px; align-items: start; }
.address-fields { display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 14px 18px; }
.field.separated { border-top: 1px dashed var(--line); padding-top: 14px; }
.field > label { font-size: 12.5px; color: var(--muted); font-weight: 550; display: flex; justify-content: space-between; gap: 8px; }
.field > label.toggle { justify-content: flex-start; color: var(--text); font-weight: 400; font-size: 13.5px; }
.readonly-value { font: 14px var(--mono); padding: 9px 0; color: var(--text); }
#macDisplay { white-space: pre-line; }
.hint { color: var(--faint); font-size: 12px; min-height: 0; }
.hint b { color: var(--muted); font-weight: 600; font-family: var(--mono); }
.hint.warn { color: var(--warn); }
.warn-text { color: var(--warn); }
.error-text { color: var(--bad); font-size: 12px; }
input[type=text], input[type=number], input[type=password], select {
  width: 100%; background: var(--field); color: var(--text); border: 1px solid var(--field-border); border-radius: 8px;
  padding: 9px 11px; font: 14px var(--mono); outline: none; transition: border-color .15s, box-shadow .15s;
}
input:focus, select:focus { border-color: var(--accent); box-shadow: 0 0 0 3px var(--accent-soft); }
input.invalid { border-color: var(--bad); box-shadow: 0 0 0 3px rgba(255, 90, 95, .15); }
input[type=number] { -moz-appearance: textfield; }
select { appearance: none; background-image: linear-gradient(45deg, transparent 50%, var(--muted) 50%), linear-gradient(135deg, var(--muted) 50%, transparent 50%); background-position: calc(100% - 16px) 50%, calc(100% - 11px) 50%; background-size: 5px 5px; background-repeat: no-repeat; }

.segmented { align-self: flex-start; display: inline-flex; background: var(--field); border: 1px solid var(--field-border); border-radius: 9px; padding: 3px; gap: 3px; flex-wrap: wrap; }
.segmented input { display: none; }
.segmented input:disabled + label { opacity: .35; cursor: not-allowed; }
.screensaver-row { display: flex; align-items: center; gap: 12px; margin: 10px 0 2px; }
.screensaver-row .row-label { color: var(--muted); font-size: 13px; min-width: 40px; }
.segmented label { padding: 6px 12px; border-radius: 6px; color: var(--muted); cursor: pointer; font-size: 13px; user-select: none; transition: background .15s, color .15s; }
.segmented input:checked + label { background: var(--accent); color: var(--on-accent); font-weight: 650; }
.segmented label:hover { color: var(--text); }
.segmented input:checked + label:hover { color: var(--on-accent); }

.toggle { display: flex; align-items: center; gap: 10px; cursor: pointer; user-select: none; padding: 6px 0; }
.toggle input { display: none; }
.toggle .track { width: 38px; height: 22px; border-radius: 99px; background: var(--track); position: relative; flex: none; transition: background .15s; }
.toggle .track::after { content: ""; position: absolute; top: 3px; left: 3px; width: 16px; height: 16px; border-radius: 50%; background: var(--knob); box-shadow: 0 1px 2px var(--shadow); transition: transform .15s, background .15s; }
.toggle input:checked + .track { background: var(--accent); }
.toggle input:checked + .track::after { transform: translateX(16px); background: var(--on-accent); }
.toggle .text { font-size: 13.5px; }

.range-row { display: flex; align-items: center; gap: 12px; }
input[type=range] { flex: 1; accent-color: var(--accent); }
.range-value { font-family: var(--mono); min-width: 52px; text-align: right; color: var(--accent); }

.zone-bar { display: flex; height: 14px; border-radius: 4px; overflow: hidden; border: 1px solid var(--line); margin-top: 6px; }
.zone-bar div { transition: flex-basis .15s; }
.subhead { grid-column: 1 / -1; margin: 6px 0 -4px; font-size: 11px; text-transform: uppercase; letter-spacing: 1.3px; color: var(--faint); font-weight: 600; border-top: 1px dashed var(--line); padding-top: 12px; }
.inactive-note { grid-column: 1 / -1; background: var(--panel-raised); border: 1px dashed var(--line); border-radius: 8px; padding: 10px 12px; color: var(--muted); font-size: 13px; }

.buttons { display: flex; flex-wrap: wrap; gap: 8px; }
.export-picker { display: inline-flex; gap: 6px; }
.disabled-look { opacity: 0.5; }
.export-picker select { width: auto; padding-right: 30px; }
button {
  font: 600 13px var(--sans); border-radius: 8px; padding: 9px 14px; cursor: pointer; border: 1px solid var(--button-border);
  background: var(--panel-raised); color: var(--text); transition: background .15s, border-color .15s, transform .05s;
}
button:hover { border-color: var(--button-hover-border); background: var(--button-hover-bg); }
button:active { transform: translateY(1px); }
button.primary { background: var(--accent); border-color: var(--accent); color: var(--on-accent); }
button.primary:hover { background: var(--accent-hover); }
button.danger { color: var(--bad); border-color: var(--bad-line); }
button.danger:hover { background: var(--bad-tint); }
button:disabled { opacity: .5; cursor: default; }
.pattern-buttons button.active { border-color: var(--accent); color: var(--accent); background: var(--accent-soft); }

body.viewer [data-admin] { display: none !important; }
.dropzone { border: 1.5px dashed var(--dashed); border-radius: 10px; padding: 18px; text-align: center; color: var(--muted); cursor: pointer; transition: border-color .15s, background .15s; }
.dropzone.hover { border-color: var(--accent); background: var(--accent-soft); color: var(--text); }
.progress { height: 8px; background: var(--field); border-radius: 99px; overflow: hidden; margin-top: 10px; display: none; }
.progress div { height: 100%; width: 0; background: var(--accent); transition: width .2s; }

.savebar {
  position: fixed; left: 50%; bottom: 18px; transform: translate(-50%, 140%); z-index: 30;
  display: flex; align-items: center; gap: 12px; padding: 10px 12px 10px 18px; border-radius: 12px;
  background: var(--popover); border: 1px solid var(--popover-border); box-shadow: 0 12px 40px var(--shadow);
  transition: transform .25s cubic-bezier(.2,.8,.2,1), visibility .25s; max-width: calc(100% - 24px); visibility: hidden;
}
.savebar.visible { transform: translate(-50%, 0); visibility: visible; }
.savebar .message { font-size: 13.5px; }
.banner { display: none; align-items: center; justify-content: space-between; gap: 12px; padding: 12px 16px; border-radius: 10px; margin-bottom: 18px; background: var(--warn-tint); border: 1px solid var(--warn-line); color: var(--warn); }
.banner.visible { display: flex; }
.power-bar { position: relative; height: 8px; margin-top: 10px; border-radius: 4px; background: var(--field); border: 1px solid var(--line); overflow: hidden; }
.power-bar .power-fill { height: 100%; width: 0; background: var(--good); transition: width .2s; }
.power-bar .power-fill.warn { background: var(--warn); } .power-bar .power-fill.bad { background: var(--bad); }
.power-bar .power-peak { position: absolute; top: 0; bottom: 0; width: 2px; left: 0; background: var(--text); opacity: .7; }
.tile .value.warn { color: var(--warn); } .tile .value.bad { color: var(--bad); }
.tile-meter { display: flex; flex-direction: column; gap: 5px; margin-top: 10px; }
.tile-meter[hidden] { display: none; }
.tile-meter-row { display: flex; align-items: center; gap: 6px; font-family: var(--mono); font-size: 10px; color: var(--muted); }
.tile-meter .audio-bar { height: 8px; border-radius: 4px; }
.power-bar { position: relative; height: 8px; margin-top: 10px; border-radius: 4px; background: var(--field); border: 1px solid var(--line); overflow: hidden; }
.power-bar .power-fill { height: 100%; width: 0; background: var(--good); transition: width .2s; }
.power-bar .power-fill.warn { background: var(--warn); } .power-bar .power-fill.bad { background: var(--bad); }
.power-bar .power-peak { position: absolute; top: 0; bottom: 0; width: 2px; left: 0; background: var(--text); opacity: .7; }
.subgrid { grid-column: 1 / -1; display: grid; grid-template-columns: repeat(auto-fit, minmax(230px, 1fr)); gap: 14px 18px; }
.subgrid[hidden] { display: none; }
.audio-meter { display: flex; flex-direction: column; gap: 6px; max-width: 560px; }
.audio-channel { display: flex; align-items: center; gap: 10px; font-family: var(--mono); font-size: 12px; }
.audio-channel-name { width: 12px; color: var(--muted); }
.audio-bar { flex: 1; height: 14px; border-radius: 7px; background: var(--field); border: 1px solid var(--line); overflow: hidden; }
.audio-bar > div { height: 100%; width: 0; background-image: linear-gradient(90deg, #2fbf5b 0 var(--orange-start, 48%), #ff9a3c var(--orange-start, 48%) var(--red-start, 70%), #e5484d var(--red-start, 70%) 100%);
                   background-size: var(--bar-width, 500px) 100%; background-repeat: no-repeat; transition: width .08s linear; }
.audio-db { width: 82px; text-align: right; color: var(--text); }
.calibration-readout { display: flex; align-items: center; gap: 14px; flex-wrap: wrap; font-family: var(--mono); font-size: 13px; }
.calibration-meter { width: 260px; max-width: 100%; height: 12px; border-radius: 6px; background: var(--field); border: 1px solid var(--line); overflow: hidden; }
.calibration-meter > div { height: 100%; width: 0; background: linear-gradient(90deg, #2fbf5b 0 48%, #ff9a3c 48% 70%, #e5484d 70% 100%); background-size: 260px 100%; transition: width .08s linear; }
.color-row { display: flex; align-items: center; gap: 14px; flex-wrap: wrap; }
.color-row input[type=color] { width: 64px; height: 40px; padding: 2px; border: 1px solid var(--line); border-radius: 8px; background: var(--field); cursor: pointer; }
.color-value { font-family: var(--mono); font-size: 13px; color: var(--text); min-width: 150px; }
.color-swatches { display: flex; gap: 6px; flex-wrap: wrap; }
.color-swatches button { width: 26px; height: 26px; min-width: 0; padding: 0; border-radius: 50%; border: 1px solid var(--popover-border); }
.running-mode { font-size: 12px; color: var(--muted); margin-bottom: 8px; }
.running-mode b { color: var(--text); }
.running-mode .unsaved { color: var(--warn); }
.revert-link { display: block; margin: 6px 0 2px 4px; background: none; border: 0; padding: 0; min-width: 0; height: auto; cursor: pointer; color: var(--warn); opacity: .75;
               font-size: 10px; font-weight: 600; letter-spacing: .5px; text-transform: uppercase; }
.revert-link::before { content: "↻ "; }
.inline-swatch { display: inline-block; width: 10px; height: 10px; border-radius: 3px; border: 1px solid var(--popover-border); margin: 0 5px -1px 0; }
.revert-link:hover { opacity: 1; text-decoration: underline; }
.toast { position: fixed; right: 18px; top: 70px; z-index: 40; display: flex; flex-direction: column; gap: 8px; }
.toast div { background: var(--popover); border: 1px solid var(--popover-border); border-left: 3px solid var(--good); padding: 10px 14px; border-radius: 8px; font-size: 13px; box-shadow: 0 8px 24px var(--shadow); animation: toast-in .2s ease-out; }
.toast div.error { border-left-color: var(--bad); }
@keyframes toast-in { from { opacity: 0; transform: translateY(-6px); } }
.overlay { position: fixed; inset: 0; z-index: 50; display: none; align-items: center; justify-content: center; background: var(--overlay); backdrop-filter: blur(4px); }
.overlay.visible { display: flex; }
.overlay .box { text-align: center; max-width: 420px; padding: 24px; }
.spinner { width: 34px; height: 34px; border-radius: 50%; border: 3px solid var(--line); border-top-color: var(--accent); margin: 0 auto 14px; animation: spin 0.9s linear infinite; }
@keyframes spin { to { transform: rotate(360deg); } }
footer { text-align: center; color: var(--faint); font-size: 12px; font-family: var(--mono); margin-top: 26px; }
[hidden] { display: none !important; }
@media (max-width: 1100px) {
  .login-level .login-prefix, .login-level .open { display: none; }
  .brand h1 .byline { display: none; }
}
@media (max-width: 720px) {
  .address-row, .address-fields { grid-template-columns: 1fr; }
  .output-row { flex-direction: column; }
  .onboard-frame { flex-direction: row; justify-content: center; gap: 12px; padding: 10px 14px; }
  .onboard-frame .pixel { width: 18px; }
  .onboard-frame .strip-legend { margin-top: 0; }
  nav { display: none; }
  .top { padding: 10px 14px; flex-wrap: wrap; row-gap: 8px; }
  .brand { flex: 1 1 100%; }
  main { padding: 14px 12px 120px; }
  .connection { margin-left: auto; }
  .login-level .open { display: none; }
  .login-level .login-prefix { display: none; }
}
/* ---- BD Eyes only (everything above is DMXinator's stylesheet, unchanged) ---- */
.panel-canvas { display: block; margin: 0 auto; width: 100%; max-width: 576px; aspect-ratio: 2 / 1; image-rendering: pixelated; background: #000; border-radius: 4px; }
.panel-canvas.square { aspect-ratio: 1 / 1; max-width: 240px; }
.strip-frame .strip-legend { max-width: 576px; margin-left: auto; margin-right: auto; }
.meter { height: 8px; margin-top: 10px; border-radius: 4px; background: var(--field); border: 1px solid var(--line); overflow: hidden; }
.meter div { height: 100%; width: 0; background: var(--good); transition: width .2s; }
.meter div.warn { background: var(--warn); } .meter div.bad { background: var(--bad); }
.code-line { font: 12px var(--mono); background: var(--field); border: 1px solid var(--field-border); border-radius: 8px; padding: 9px 11px; overflow-x: auto; white-space: nowrap; color: var(--text); }
.convert-box { display: none; margin-top: 16px; }
.image-list { display: grid; gap: 8px; }
.image-item { display: flex; align-items: center; gap: 10px; padding: 8px 10px; background: var(--panel-raised); border: 1px solid var(--line); border-radius: 8px; }
.image-item.current { border-color: var(--accent); box-shadow: 0 0 0 3px var(--accent-soft); }
.image-item .name { flex: 1; font-family: var(--mono); font-size: 13px; word-break: break-all; }
.image-item .meta { color: var(--muted); font-family: var(--mono); font-size: 12px; white-space: nowrap; }
button.small { padding: 6px 10px; font-size: 12px; }
.logo-grid { display: grid; grid-template-columns: repeat(auto-fill, minmax(92px, 1fr)); gap: 8px; }
.logo-tile { background: var(--panel-raised); border: 1px solid var(--line); border-radius: 8px; padding: 8px; text-align: center; font: 12px var(--mono); }
.logo-tile canvas { width: 64px; height: 64px; image-rendering: pixelated; background: #000; border-radius: 4px; display: block; margin: 0 auto 6px; }
.logo-tile button { margin-top: 6px; }
body.follower [data-leader] { display: none !important; }
  #roomCanvas { display: block; width: 100%; max-width: 640px; aspect-ratio: 640 / 330; background: var(--field, #0f1013);
                border: 1px solid var(--line, #2a2e35); border-radius: 8px; }
  .radar-people { display: flex; flex-wrap: wrap; gap: 6px 18px; margin: 8px 0 4px; font-family: var(--mono, monospace); font-size: 12px; }
  .radar-people .person-dot { display: inline-block; width: 10px; height: 10px; border-radius: 50%; margin-right: 6px; vertical-align: -1px; }
</style>

<script>
// Theme before first paint: "auto" (default) follows the device; choice kept in this browser
(function () {
  let themeChoice = "auto";
  try { themeChoice = localStorage.getItem("bdeyes.theme") || "auto"; } catch (error) { /* no storage */ }
  const prefersLight = window.matchMedia && window.matchMedia("(prefers-color-scheme: light)").matches;
  document.documentElement.dataset.theme = themeChoice === "auto" ? (prefersLight ? "light" : "dark") : themeChoice;
})();
</script>
</head>
<body>
<div class="top">
  <div class="brand">
    <div class="brand-dot" id="brandDot"></div>
    <div style="min-width:0">
      <h1><span id="nodeTitle">BD Eyes</span><span class="byline"> - By TomTek Designs</span></h1>
      <small id="nodeSubtitle">connecting…</small>
    </div>
  </div>
  <nav>
    <a href="#network">Network</a><a href="#builtin" data-leader>Content</a><a href="#input" data-leader>Input</a><a href="#matrix">Matrix Display</a><a href="#spectrum" data-leader id="spectrumNavLink" hidden>RTA Spectrum</a><a href="#tools">Tools</a>
  </nav>
  <span class="login-level" id="sideLevel"></span>
  <span class="theme-switch" id="themeSwitch" role="group" aria-label="Theme">
    <button type="button" data-theme-choice="auto" title="Follow this device's light / dark setting">Auto</button><button type="button" data-theme-choice="light" title="Light theme">Light</button><button type="button" data-theme-choice="dark" title="Dark theme">Dark</button>
  </span>
  <span class="connection" id="connection">…</span>
</div>

<main>
  <div class="banner" id="rebootBanner">
    <span id="rebootBannerText">Some changes take effect after a reboot.</span>
    <button class="primary" type="button" data-action="reboot">Reboot now</button>
  </div>
  <div class="banner" id="setupBanner">
    <span id="setupBannerText">Setup mode: this board is running its own access point. Enter your WiFi network under Network to join it.</span>
  </div>
  <div class="banner" id="followerBanner">
    <span id="followerBannerText">This is the Right panel. It follows the Left panel.</span>
    <a id="leaderLink" href="#"><button type="button" class="primary">Open Left page</button></a>
  </div>
  <div class="banner" id="otherLeftBanner">
    <span id="otherLeftBannerText"></span>
  </div>
  <div class="banner" id="noFollowerBanner">
    <span>The Right panel hasn't been seen on the network. Uploads only go to this board until it is.</span>
  </div>

  <section class="live" aria-label="Live status">
    <div class="live-head">
      <h2>Live output</h2>
      <div class="pattern-status"><span id="modePillLabel">Showing</span><span class="mode-pill" id="modePill">—</span></div>
    </div>
    <div class="strip-frame">
      <canvas class="panel-canvas" id="liveCanvas" width="96" height="48"></canvas>
      <div class="strip-legend"><span id="liveName">—</span><span id="liveSize">—</span></div>
    </div>
    <div class="tiles">
      <div class="tile"><label>Showing</label><div class="value" id="inputValue">—</div><div class="sub" id="inputSub">—</div></div>
      <div class="tile"><label id="networkLabel">Network</label><div class="value" id="networkValue">—</div><div class="sub" id="networkSub">—</div></div>
      <div class="tile"><label>Other panel</label><div class="value" id="peerValue">—</div><div class="sub" id="peerSub">—</div></div>
      <div class="tile"><label>Network audio</label><div class="value" id="audioValue">—</div><div class="sub" id="audioSub">—</div></div>
      <div class="tile"><label>Storage</label><div class="value" id="storageValue">—</div><div class="sub" id="storageSub">—</div>
        <div class="meter"><div id="storageFill"></div></div></div>
      <div class="tile" id="powerTile"><label>Power (est.)</label><div class="value" id="powerValue">—</div><div class="sub two-lines" id="powerSub">—</div>
        <div class="power-bar" title="Estimated draw from this panel's supply: the picture being shown and the brightness, plus the board itself"><div class="power-fill" id="powerFill"></div><div class="power-peak" id="powerPeak"></div></div></div>
      <div class="tile"><label>Uptime</label><div class="value" id="uptimeValue">—</div><div class="sub" id="uptimeSub">—</div></div>
    </div>
  </section>

  <form id="settingsForm" autocomplete="off" novalidate>

  <section class="card" id="network">
    <header><h2>Network</h2><p>Address, name and identity on the LAN</p></header>
    <div class="body grid">
      <div class="field"><label for="hostname">Hostname</label>
        <input type="text" id="hostname" name="hostname" maxlength="31" spellcheck="false">
        <div class="hint" id="hostnameHint"></div></div>
      <div class="subhead" id="staticHeading">Static address</div>
      <div class="address-row">
        <div class="field"><label>Addressing</label>
          <label class="toggle"><input type="checkbox" name="useDhcp" id="useDhcp"><span class="track"></span><span class="text">DHCP</span></label>
          <div class="hint" id="dhcpHint"></div></div>
        <div class="address-fields">
          <div class="field"><label for="staticIp">IP address</label><input type="text" id="staticIp" name="staticIp" inputmode="decimal"></div>
          <div class="field"><label for="staticSubnet">Subnet mask</label><input type="text" id="staticSubnet" name="staticSubnet" inputmode="decimal"></div>
          <div class="field"><label for="staticGateway">Gateway</label><input type="text" id="staticGateway" name="staticGateway" inputmode="decimal"><div class="hint warn" id="gatewayHint" hidden></div></div>
          <div class="field"><label for="staticDns">DNS server</label><input type="text" id="staticDns" name="staticDns" inputmode="decimal"></div>
        </div>
      </div>
      <div class="subhead">WiFi</div>
      <div class="field" id="wifiSsidField"><label for="wifiSsid">Network (SSID)</label>
        <input type="text" id="wifiSsid" name="wifiSsid" maxlength="32" spellcheck="false" autocomplete="off" list="wifiNetworks">
        <datalist id="wifiNetworks"></datalist>
        <div class="hint" id="wifiSsidHint"></div></div>
      <div class="field" id="wifiPasswordField"><label for="wifiPassword">WiFi password</label>
        <input type="password" id="wifiPassword" name="wifiPassword" maxlength="63" autocomplete="new-password">
        <div class="hint">Leave empty to keep the saved one. 8 to 63 characters.</div></div>
      <div class="field wide"><label>WiFi status</label>
        <div class="readonly-value" id="wifiStatus">—</div>
        <div class="buttons" style="margin-top:6px">
          <button type="button" data-action="wifiScan">Scan for networks</button>
          <button type="button" class="danger" data-action="wifiForget">Forget network</button>
        </div>
        <div class="hint" id="wifiPortalHint"></div></div>
      <div class="subhead">Pair</div>
      <div class="field wide"><label>This board is</label>
        <div class="segmented" data-name="side">
          <input type="radio" name="side" id="side0" value="0"><label for="side0">Left (leader)</label>
          <input type="radio" name="side" id="side1" value="1"><label for="side1">Right (follower)</label>
        </div>
        <div class="hint">Set one board to each. Left's page controls both panels and sends the show to Right over the network (UDP 5605).</div></div>
      <div class="subhead">Hardware addresses</div>
      <div class="field">
        <div class="readonly-value" id="macDisplay">—</div></div>
    </div>
  </section>

  <section class="card" id="builtin" data-leader>
    <header><h2>Content</h2><p id="builtInSubtitle">What the panels show: the first look in the list that is ready</p></header>
    <div class="body grid">
      <div class="field wide"><label>Showing now</label>
        <div class="running-mode" id="priorityNow">—</div></div>
      <div class="field"><label for="priority1">Priority 1</label>
        <select id="priority1" name="priority1"><option value="3">Scoreboard</option><option value="2">RTA Spectrum</option><option value="1">Eyes</option><option value="0">Images</option><option value="4">Flag</option></select>
        <div class="hint" id="priority1State"></div></div>
      <div class="field"><label for="priority2">Priority 2</label>
        <select id="priority2" name="priority2"><option value="3">Scoreboard</option><option value="2">RTA Spectrum</option><option value="1">Eyes</option><option value="0">Images</option><option value="4">Flag</option><option value="5">— None —</option></select>
        <div class="hint" id="priority2State"></div></div>
      <div class="field"><label for="priority3">Priority 3</label>
        <select id="priority3" name="priority3"><option value="3">Scoreboard</option><option value="2">RTA Spectrum</option><option value="1">Eyes</option><option value="0">Images</option><option value="4">Flag</option><option value="5">— None —</option></select>
        <div class="hint" id="priority3State"></div></div>
      <div class="field"><label for="finalHoldMinutes">Scoreboard after Final (min)</label><input type="number" id="finalHoldMinutes" name="finalHoldMinutes">
        <div class="hint">The Scoreboard is ready from Pregame until this long after Final.</div></div>
      <div class="field wide"><div class="hint" id="priorityHint"></div></div>
      <div class="subgrid" id="eyesLook" hidden>
        <div class="subhead">Eyes</div>
        <div class="field wide"><label for="eyeStyle">Eye style</label>
          <select id="eyeStyle" name="eyeStyle">
            <option value="0">Classic</option>
            <option value="1">Bette Davis</option>
            <option value="2">Cleopatra</option>
            <option value="3">Sexy</option>
            <option value="4">Cartoon</option>
          </select>
          <div class="hint" id="eyeStyleHint"></div></div>
        <div class="field wide"><label for="eyeColor">Iris color</label>
          <div class="color-row">
            <input type="color" id="eyeColor" name="eyeColor">
            <span class="color-value" id="eyeColorValue">—</span>
            <div class="color-swatches" id="eyeSwatches"></div>
          </div>
          <div class="hint">Both eyes look and blink together; the Left board drives the motion.</div></div>
        <div class="subhead">Follow people</div>
        <div class="field"><label>Follow people</label>
          <label class="toggle"><input type="checkbox" name="followPeople" id="followPeople"><span class="track"></span><span class="text">Look at people in the room</span></label>
          <div class="hint">Needs an HLK-LD2450 radar on the Left board: TX to IO46 and GND on the GPIO header, 5 V from the board's power supply (the header has only 3V3). Mount it midway between the panels, facing the room.</div></div>
        <div class="field"><label>Mirror</label>
          <label class="toggle"><input type="checkbox" name="radarMirror" id="radarMirror"><span class="track"></span><span class="text">Swap left and right</span></label>
          <div class="hint">Walk to your right: the dot below and the eyes should move right. If they go left, turn this on.</div></div>
        <div class="field"><label for="panelSpacingMm">Panel spacing (mm)</label><input type="number" id="panelSpacingMm" name="panelSpacingMm">
          <div class="hint">Centre of the Left panel to centre of the Right panel. Lets each eye turn toward the person from its own panel.</div></div>
        <div class="field wide"><label>Radar area</label>
          <canvas id="roomCanvas" width="640" height="330"></canvas>
          <div class="radar-people" id="radarPeopleList"></div>
          <div class="hint" id="radarStatusText">—</div></div>
      </div>
      <div class="subgrid" id="flagLook" hidden>
        <div class="subhead">Flag</div>
        <div class="field"><label>Wave</label>
          <label class="toggle"><input type="checkbox" name="flagWave" id="flagWave"><span class="track"></span><span class="text">The flag waves</span></label>
          <div class="hint">A US flag on each panel. Both panels wave together. Off shows it still.</div></div>
      </div>
      <div class="subgrid" id="imagesLook" hidden>
        <div class="subhead">Images</div>
        <div class="field"><label>Slideshow</label>
          <label class="toggle"><input type="checkbox" name="slideshowOn" id="slideshowOn"><span class="track"></span><span class="text">Step through all images</span></label>
          <div class="hint">Off holds the current image.</div></div>
        <div class="field"><label for="slideSeconds">Seconds per image</label><input type="number" id="slideSeconds" name="slideSeconds">
          <div class="hint">Animations always finish their loop before moving on.</div></div>
        <div class="subhead">Library</div>
        <div class="field wide">
          <div class="buttons" style="margin-bottom:8px"><button type="button" data-action="nextImage">Next image</button></div>
          <div class="image-list" id="imageList"></div>
          <div class="hint"><b>name_L</b> / <b>name_R</b> make a pair: each panel shows its own half.</div></div>
      </div>
      <div class="subgrid" id="gameLook" hidden>
        <div class="subhead">Scoreboard (Q-SYS NFL Game Day Controller)</div>
        <div class="field"><label>Style</label>
          <div class="segmented" data-name="gameStyle">
            <input type="radio" name="gameStyle" id="gameStyle0" value="0"><label for="gameStyle0">Full</label>
            <input type="radio" name="gameStyle" id="gameStyle1" value="1"><label for="gameStyle1">Logos only</label>
          </div>
          <div class="hint">Home team on the Left panel, away team on the Right.</div></div>
        <div class="field"><label for="eventSeconds">Scoring animation (s)</label><input type="number" id="eventSeconds" name="eventSeconds">
          <div class="hint">Touchdown and Score play <b>touchdown_KC</b> / <b>touchdown</b> or <b>score_KC</b> / <b>score</b> from Images, else flash the logo.</div></div>
        <div class="field wide"><label>Game data now</label><div class="readonly-value" id="gameReadout">—</div></div>
        <div class="field wide"><label>Q-SYS sends to this board</label><div class="code-line" id="gameUrlExample">—</div>
          <div class="hint">GET or POST, any fields: home, homeName, homeRecord, homeScore, away, awayName, awayRecord, awayScore, possession (home/away/none), status (pregame, live, redzone, touchdown, score, final), statusText (bottom line), eventTeam. The Scoreboard comes up by itself from Pregame (see Content above).</div></div>
        <div class="subhead" id="logoSizeLabel">Team logos</div>
        <div class="field wide">
          <div class="logo-grid" id="logoGrid"></div>
          <div class="hint">Add one below with <b>Save as → Team logo</b>, named by team code (KC, BUF, …). Scoring animations are full-panel images named like <b>touchdown</b> or <b>touchdown_KC</b>.</div></div>
        <div class="subhead">Teams from ESPN</div>
        <div class="field"><label for="espnLogoStyle">Logo style</label>
          <select id="espnLogoStyle">
            <option value="500-dark/scoreboard">Scoreboard, for dark backgrounds</option>
            <option value="500-dark">Full logo, for dark backgrounds</option>
            <option value="500/scoreboard">Scoreboard, standard</option>
            <option value="500">Full logo, standard</option>
          </select>
          <div class="hint">The scoreboard versions are simplified for small sizes.</div></div>
        <div class="field"><label>Team list</label><div class="readonly-value" id="teamListReadout">—</div></div>
        <div class="field wide">
          <div class="buttons"><button type="button" data-action="espnRefresh" id="espnRefreshButton">Refresh teams and logos from ESPN</button></div>
          <div class="hint" id="espnStatus">Gets every NFL team's name, colours and logo. Names and colours fill in when Q-SYS doesn't send them; the HOME / AWAY line shows the team colour. Logos are saved on both panels.</div></div>
      </div>
      <div class="subgrid" id="uploadLook" hidden>
        <div class="subhead" id="uploadHeading">Add image or team logo</div>
        <div class="field wide">
          <div class="dropzone" id="imageDropzone">Drop a JPG, PNG, GIF or WebP here, or click to choose<br>
            <span class="hint">Animated GIF / WebP keep their animation in Chrome, Edge and recent Safari.</span></div>
          <input type="file" id="filePicker" accept="image/*" hidden>
          <div class="convert-box" id="convertBox">
            <div class="grid" style="margin-bottom:14px">
              <div class="field">
                <label>Save as</label>
                <div class="segmented">
                  <input type="radio" name="uploadKind" id="kindBoth" value="both" checked><label for="kindBoth">Both panels</label>
                  <input type="radio" name="uploadKind" id="kindLeft" value="L"><label for="kindLeft">Left only</label>
                  <input type="radio" name="uploadKind" id="kindRight" value="R"><label for="kindRight">Right only</label>
                  <input type="radio" name="uploadKind" id="kindLogo" value="logo"><label for="kindLogo">Team logo</label>
                </div>
                <span class="hint" id="kindHint">Same picture on both panels.</span>
              </div>
            </div>
            <div class="strip-frame">
              <canvas class="panel-canvas" id="previewCanvas" width="96" height="48"></canvas>
              <div class="strip-legend"><span>Preview</span><span id="frameInfo">—</span></div>
            </div>
            <div class="grid" style="margin-top:14px">
              <div class="field">
                <label>Fit</label>
                <div class="segmented">
                  <input type="radio" name="fitMode" id="fitCover" value="cover" checked><label for="fitCover">Fill</label>
                  <input type="radio" name="fitMode" id="fitContain" value="contain"><label for="fitContain">Fit</label>
                  <input type="radio" name="fitMode" id="fitStretch" value="stretch"><label for="fitStretch">Stretch</label>
                </div>
                <span class="hint"><b>Fill</b> crops the edges, <b>Fit</b> adds black bars.</span>
              </div>
              <div class="field">
                <label>Saturation boost</label>
                <div class="range-row"><input type="range" id="saturationBoost" min="0" max="100" value="20"><span class="range-value" id="saturationValue">20%</span></div>
                <span class="hint">LEDs look washed out without a little extra colour.</span>
              </div>
              <div class="field">
                <label id="nameLabel">Name</label>
                <input type="text" id="imageNameInput" maxlength="24">
                <span class="hint" id="nameHint">Letters, numbers, - and _ . Same name replaces the old one.</span>
              </div>
            </div>
            <div class="buttons" style="margin-top:16px">
              <button type="button" class="primary" id="uploadButton">Upload</button>
              <span class="hint" id="uploadStatus"></span>
            </div>
            <div class="progress" id="uploadProgress"><div id="uploadProgressFill"></div></div>
          </div></div>
      </div>
    </div>
  </section>

  <section class="card" id="input" data-leader>
    <header><h2>Input</h2><p id="inputSubtitle">The network audio stream behind the RTA Spectrum</p></header>
    <div class="body grid">
      <div class="field wide"><label>Stream</label>
        <div class="readonly-value" id="audioStreamStatus">—</div></div>
      <div class="field"><label for="aesGroup">Multicast group</label><input type="text" id="aesGroup" name="aesGroup" inputmode="decimal"></div>
      <div class="field"><label for="aesPort">UDP port</label><input type="number" id="aesPort" name="aesPort"></div>
      <div class="subhead">Stream format (AES67: 24-bit big-endian PCM, 48 kHz)</div>
      <div class="field"><label for="aesChannels">Channels</label><input type="number" id="aesChannels" name="aesChannels">
        <div class="hint">0 = read it from the stream. Left shows channel 1, Right channel 2.</div></div>
      <div class="field wide"><div class="hint">From a Q-SYS AES67 transmitter, or Dante in AES67 mode. Only one stream on the group is followed.</div></div>
      <div class="subhead">When the RTA Spectrum is ready</div>
      <div class="field"><label for="silenceDb">Silence level (dBFS)</label><input type="number" id="silenceDb" name="silenceDb">
        <div class="hint" id="silenceHint">Audio quieter than this counts as silent.</div></div>
      <div class="field"><label for="silenceSeconds">Silent for (s)</label><input type="number" id="silenceSeconds" name="silenceSeconds">
        <div class="hint">Then the RTA hands over to the next look in the Content list. It's back as soon as the audio is.</div></div>
      <div class="field"><label for="audioTimeoutMs">Stream lost after (ms)</label><input type="number" id="audioTimeoutMs" name="audioTimeoutMs">
        <div class="hint">No packets for this long also counts as no audio.</div></div>
    </div>
  </section>

  <section class="card" id="matrix">
    <header><h2>Matrix Display</h2><p>Panel model, scan rate, driver chip, clock phase, brightness and power</p></header>
    <div class="body grid">
      <div class="field"><label for="panelModel">Panel model</label>
        <select id="panelModel" name="panelModel"></select>
        <div class="hint" id="panelModelHint"></div></div>
      <div class="field"><label for="panelScan">Scan rate</label>
        <select id="panelScan" name="panelScan">
          <option value="0">Auto (model default)</option>
          <option value="16">1/16</option>
          <option value="20">1/20</option>
          <option value="24">1/24</option>
          <option value="32">1/32</option>
        </select>
        <div class="hint" id="panelScanHint"></div></div>
      <div class="field"><label for="panelDriver">Driver chip</label>
        <select id="panelDriver" name="panelDriver"></select>
        <div class="hint">Shift register for Waveshare's panels. Try <b>FM6126A</b> on other panels that stay black.</div></div>
      <div class="field"><label for="panelDecoder">Row decoder</label>
        <select id="panelDecoder" name="panelDecoder"></select>
        <div class="hint">Waveshare's 96x48 <b>V2</b> needs <b>SM5368</b>; the panel stays black (or shows a few stray rows) with the wrong one. V1 panels: Standard.</div></div>
      <div class="field"><label>Clock phase</label>
        <label class="toggle"><input type="checkbox" name="clockPhaseInvert" id="clockPhaseInvert"><span class="track"></span><span class="text">Invert</span></label>
        <div class="hint">Flip if the picture is shifted by a pixel or has colour fringes.</div></div>
      <div class="field wide" data-leader><label for="brightness">Brightness</label>
        <div class="range-row"><input type="range" id="brightness" name="brightness"><span class="range-value" id="brightnessValue">—</span></div></div>
      <div class="field"><label for="supplyMa">Power supply (mA at 5 V)</label><input type="number" id="supplyMa" name="supplyMa" min="500" max="20000" step="100">
        <div class="hint" id="supplyHint"></div></div>
    </div>
  </section>

  <section class="card" id="spectrum" data-leader hidden>
    <header><h2>RTA Spectrum</h2><p>Real-time analyser bars from the network audio stream</p></header>
    <div class="body grid">
      <div class="field wide"><label>Audio level</label>
        <div class="readonly-value" id="spectrumLevel">—</div></div>
      <div class="field wide"><label for="spectrumGain">Sensitivity</label>
        <div class="range-row"><input type="range" id="spectrumGain" name="spectrumGain"><span class="range-value" id="spectrumGainValue">—</span></div>
        <div class="hint">±30 dB. Raise it if the bars stay low, lower it if they sit at the top.</div></div>
      <div class="field"><label>Layout</label>
        <label class="toggle"><input type="checkbox" name="spectrumMirror" id="spectrumMirror"><span class="track"></span><span class="text">Bass in the middle</span></label>
        <div class="hint">On: the Left panel runs high to low, so the bass of both panels meets in the middle.</div></div>
      <div class="field wide"><div class="hint">24 bands, 45 Hz to 16 kHz (fewer, wider bars on 64- and 80-pixel panels). Stream settings are in Input.</div></div>
    </div>
  </section>

  </form>

  <section class="card" id="tools">
    <header><h2>Tools</h2><p id="toolsSubtitle">Test pattern, maintenance and firmware — these act immediately</p></header>
    <div class="body grid">
      <div class="field wide"><label>Test pattern</label>
        <div class="buttons pattern-buttons"><button type="button" data-action="testPattern">Colour bars (10 s)</button></div>
        <div class="hint">Six colour bars, a white border and a diagonal from the top-left corner.</div></div>
      <div class="field wide separated"><label>Device</label>
        <div class="buttons">
          <button type="button" data-action="exportSettings">Export settings</button>
          <button type="button" data-action="import">Import settings…</button>
          <input type="file" id="importFile" accept=".json,application/json" hidden>
          <button type="button" data-action="reboot">Reboot</button>
          <button type="button" class="danger" data-action="factoryReset">Factory reset</button>
        </div></div>
      <div class="field wide separated"><label>Upload firmware (.bin)</label>
        <div class="dropzone" id="dropzone">Drop a <b>.bin</b> here, or click to choose</div>
        <input type="file" id="firmwareFile" accept=".bin" hidden>
        <div class="progress" id="firmwareProgress"><div></div></div>
        <div class="hint" id="firmwareHint">In the Arduino IDE: Sketch → Export Compiled Binary, then drop the <b>.bin</b> (not the merged one) here.</div></div>
    </div>
  </section>
  <footer id="footer">—</footer>
</main>

<div class="savebar" id="savebar">
  <span class="message" id="savebarMessage">Unsaved changes</span>
  <button type="button" data-action="discard">Discard</button>
  <button type="button" class="primary" data-action="save">Save</button>
</div>
<div class="toast" id="toast"></div>
<div class="overlay" id="overlay"><div class="box"><div class="spinner"></div><div id="overlayTitle" style="font-size:16px;font-weight:650;margin-bottom:6px">Rebooting…</div><div id="overlayText" class="hint"></div></div></div>
<script>
"use strict";
// Settings form, save bar, reboot overlay, Tools and collapsible cards are
// shared with DMXinator: keep the two pages in step when changing them.
const MODE_NAMES = ["Images", "Eyes", "RTA Spectrum", "Scoreboard", "Flag"];
const BUILT_IN_LOOK_NAMES = ["Images", "Eyes", "RTA Spectrum", "Scoreboard", "Flag"];
const panelState = { width: 96, height: 48, logoSize: 48, maxFrames: 150, side: 0, peerIp: "", following: false, mode: 1, activeMode: 1 };
let sourceFrames = [];
let convertedFrames = [];

const byId = (elementId) => document.getElementById(elementId);
const form = byId("settingsForm");
let savedSettings = null, schema = {}, meta = {}, latestStatus = null;
let knownRevision = null, waitingForReboot = false, lastStatusOkMs = 0;
const STATUS_TIMEOUT_MS = 1500;        // a status reply slower than this counts as a miss
const OFFLINE_AFTER_MS  = 4000;        // no good reply for this long = offline

// ---------- helpers ----------
function toast(message, isError) {
  const note = document.createElement("div");
  if (isError) note.className = "error";
  note.textContent = message;
  byId("toast").appendChild(note);
  setTimeout(() => note.remove(), isError ? 6000 : 3500);
}
async function api(path, options, timeoutMs) {
  // A pulled cable makes fetch() hang instead of failing, so give up after timeoutMs.
  const abortController = timeoutMs ? new AbortController() : null;
  const abortTimer = abortController ? setTimeout(() => abortController.abort(), timeoutMs) : null;
  let response;
  try {
    response = await fetch(path, Object.assign({ cache: "no-store" }, options || {}, abortController ? { signal: abortController.signal } : {}));
  } finally {
    if (abortTimer) clearTimeout(abortTimer);
  }
  let body = null;
  try { body = await response.json(); } catch (parseError) { body = null; }
  if (!response.ok || (body && body.ok === false)) {
    const error = new Error((body && body.error) || ("HTTP " + response.status));
    error.body = body;
    throw error;
  }
  return body;
}
function post(path, parameters) {
  return api(path, { method: "POST", body: new URLSearchParams(parameters || {}) });
}
const postForm = post;                     // image library code uses this name
const refreshStatus = () => pollStatus();  // and this one
function formatBytes(byteCount) {
  if (byteCount >= 1048576) return (byteCount / 1048576).toFixed(1) + " MB";
  return Math.round(byteCount / 1024) + " KB";
}
function formatUptime(totalSeconds) {
  const days = Math.floor(totalSeconds / 86400);
  const hours = Math.floor(totalSeconds % 86400 / 3600);
  const minutes = Math.floor(totalSeconds % 3600 / 60);
  if (days) return days + "d " + hours + "h";
  if (hours) return hours + "h " + minutes + "m";
  return minutes + "m " + (totalSeconds % 60) + "s";
}
function checkedValue(name) {
  const field = form.elements[name];
  if (!field) return null;
  if (field instanceof RadioNodeList) return field.value;
  return field.type === "checkbox" ? field.checked : field.value;
}

// ---------- form <-> settings ----------
function fillForm(values) {
  for (const [key, value] of Object.entries(values)) {
    const field = form.elements[key];
    if (!field) continue;
    if (field instanceof RadioNodeList) { field.value = String(value); continue; }
    if (field.type === "checkbox") field.checked = !!value;
    else if (field.type === "password") field.value = "";
    else field.value = value;
  }
  // The board never sends saved passwords back, so clear these here; otherwise
  // a password just saved stays in its box and counts as an unsaved change
  form.querySelectorAll("input[type=password]").forEach((passwordField) => { passwordField.value = ""; });
  clearFieldErrors();
  refreshDerived();
}
function readForm() {
  const values = {};
  for (const key of Object.keys(schema)) {
    const field = form.elements[key];
    if (!field) continue;
    if (field instanceof RadioNodeList) values[key] = field.value;
    else if (field.type === "checkbox") values[key] = field.checked ? "1" : "0";
    else if (field.type === "password") { if (field.value !== "") values[key] = field.value; }
    else values[key] = field.value.trim();
  }
  return values;
}
function savedAsFormValues() {
  const values = {};
  for (const key of Object.keys(schema)) {
    if (key === "wifiPassword") continue;
    const value = savedSettings[key];
    values[key] = typeof value === "boolean" ? (value ? "1" : "0") : String(value);
  }
  return values;
}
function changedKeys() {
  if (!savedSettings) return [];
  const current = readForm(), saved = savedAsFormValues(), changed = [];
  for (const key of Object.keys(current)) {
    if (key === "wifiPassword") { changed.push(key); continue; }
    const currentValue = current[key], savedValue = saved[key];
    const bothNumeric = currentValue !== "" && !isNaN(currentValue) && !isNaN(savedValue);
    if (bothNumeric ? Number(currentValue) !== Number(savedValue) : String(currentValue).toLowerCase() !== String(savedValue).toLowerCase()) changed.push(key);
  }
  return changed;
}
function updateSavebar() {
  const changed = changedKeys();
  const needsReboot = changed.some((key) => schema[key] && schema[key].reboot);
  byId("savebar").classList.toggle("visible", changed.length > 0);
  byId("savebarMessage").textContent = changed.length + (changed.length === 1 ? " unsaved change" : " unsaved changes") +
                                       (needsReboot ? " · needs reboot" : "");
}
function clearFieldErrors() {
  form.querySelectorAll(".invalid").forEach((field) => field.classList.remove("invalid"));
  form.querySelectorAll(".error-text").forEach((note) => note.remove());
}
function showFieldErrors(fieldErrors) {
  let firstField = null;
  for (const [key, message] of Object.entries(fieldErrors)) {
    const field = form.elements[key];
    const element = field instanceof RadioNodeList ? field[0] : field;
    if (!element) continue;
    element.classList.add("invalid");
    setCardCollapsed(element.closest(".card"), false);      // show the field that needs fixing
    const note = document.createElement("div");
    note.className = "error-text";
    note.textContent = message;
    element.closest(".field").appendChild(note);
    firstField = firstField || element;
  }
  if (firstField) firstField.scrollIntoView({ block: "center" });
}

// ---------- derived hints and visibility ----------
function scanAllowed(modelInfo, scanDivider) {
  return scanDivider === 0 || scanDivider === modelInfo.height / 2 || scanDivider === modelInfo.height / 4;
}
function refreshDerived() {
  if (!savedSettings) return;
  // Content: the priority list (the first ready look shows)
  const priorityLooks = [1, 2, 3].map((slotNumber) => Number(byId("priority" + slotNumber).value));
  const lookListed = (look) => priorityLooks.includes(look);
  const rtaListed = lookListed(2);
  byId("spectrum").hidden = !rtaListed;
  byId("spectrumNavLink").hidden = !rtaListed;
  byId("inputSubtitle").textContent = rtaListed ? "The network audio stream behind the RTA Spectrum"
    : "Not in use: the RTA Spectrum isn't in the Content list";
  byId("eyesLook").hidden = !lookListed(1);
  byId("imagesLook").hidden = !lookListed(0);
  byId("gameLook").hidden = !lookListed(3);
  byId("flagLook").hidden = !lookListed(4);
  byId("uploadLook").hidden = !lookListed(0) && !lookListed(3);
  byId("uploadHeading").textContent = !lookListed(0) ? "Add a team logo or scoring animation"
    : !lookListed(3) ? "Add image" : "Add image or team logo";
  // Eyes and Images are always ready, so nothing listed after them can show
  const alwaysReadyIndex = priorityLooks.findIndex((look) => look === 0 || look === 1 || look === 4);
  const hiddenBelow = alwaysReadyIndex < 0 ? [] : [...new Set(priorityLooks.slice(alwaysReadyIndex + 1)
    .filter((look) => look < 5 && look !== priorityLooks[alwaysReadyIndex]))];
  byId("priorityHint").innerHTML = "Ready when: <b>Scoreboard</b> from Pregame until the time after Final · <b>RTA Spectrum</b> while audio plays (silence settings in Input) · <b>Eyes</b>, <b>Images</b> and the <b>Flag</b> always." +
    (hiddenBelow.length ? " <span class='unsaved'>" + hiddenBelow.map((look) => BUILT_IN_LOOK_NAMES[look]).join(" and ") +
      " won't show: " + BUILT_IN_LOOK_NAMES[priorityLooks[alwaysReadyIndex]] + " above " + (hiddenBelow.length > 1 ? "them" : "it") +
      " is always ready.</span>" : "");
  if (latestStatus && latestStatus.priorityStatus) {
    const shownName = BUILT_IN_LOOK_NAMES[latestStatus.activeMode] || "—";
    byId("priorityNow").innerHTML = latestStatus.manualLook >= 0
      ? "<b>" + shownName + "</b>, picked by hand · the list takes over again when it changes its mind"
      : latestStatus.prioritySlot ? "<b>" + shownName + "</b> · priority " + latestStatus.prioritySlot
      : "<b>" + shownName + "</b> · nothing is ready, so the last look in the list shows";
    latestStatus.priorityStatus.forEach((slotState, slotIndex) => {
      const stateHint = byId("priority" + (slotIndex + 1) + "State");
      if (priorityLooks[slotIndex] !== slotState.look) { stateHint.textContent = "Save to apply"; return; }
      stateHint.textContent = slotState.look >= 5 ? "" : (slotState.ready ? "Ready · " : "Not ready · ") + slotState.detail;
    });
    byId("silenceHint").textContent = "Audio quieter than this counts as silent." +
      (rtaListed && latestStatus.audioLevelDb > -120 ? " Now: " + latestStatus.audioLevelDb + " dBFS." : "");
  }

  // Network: address fields only matter without DHCP
  const usingDhcp = byId("useDhcp").checked;
  byId("staticHeading").textContent = usingDhcp ? "Address (DHCP)" : "Static address";
  byId("dhcpHint").textContent = usingDhcp ? "The router assigns the address. Off = the fixed address on the right." :
    "Ethernet and WiFi both use this address.";
  ["staticIp", "staticSubnet", "staticGateway", "staticDns"].forEach((fieldId) => { byId(fieldId).disabled = usingDhcp; });
  const defaultName = meta.defaultHostnames ? meta.defaultHostnames[Number(checkedValue("side")) || 0] : "bdeyes";
  byId("hostname").placeholder = defaultName;
  byId("hostnameHint").textContent = "Reach this page at http://" + (byId("hostname").value || defaultName) + ".local — empty uses " + defaultName + ".";

  // Matrix Display: model / scan hints, scan rates that can't work are greyed
  const modelInfo = (meta.panelModels || [])[Number(byId("panelModel").value)];
  if (modelInfo) {
    byId("panelModelHint").textContent = modelInfo.width + " × " + modelInfo.height + " pixels, 1/" + modelInfo.scan + " scan";
    Array.from(byId("panelScan").options).forEach((scanOption) => { scanOption.disabled = !scanAllowed(modelInfo, Number(scanOption.value)); });
    const scanInUse = Number(byId("panelScan").value) || modelInfo.scan;
    byId("panelScanHint").textContent = scanInUse === modelInfo.height / 4
      ? "Four-scan layout (1/" + scanInUse + " on " + modelInfo.height + " rows): remapped in software."
      : "Standard layout: 1/" + scanInUse + " on " + modelInfo.height + " rows.";
  }
  byId("brightnessValue").textContent = Math.round(Number(byId("brightness").value) / 2.55) + "%";
  // Power supply: what full white could draw at this brightness, against the supply
  if (modelInfo) {
    const idleWatts = meta.powerIdleWatts || 1.5;
    const supplyWatts = (Number(byId("supplyMa").value) || 0) * 5 / 1000;
    const fullWhiteWatts = idleWatts + Math.max(0, modelInfo.watts - idleWatts) * Number(byId("brightness").value) / 255;
    let supplyHintHtml = "Each board's own panel supply; the Power (est.) tile shows the draw against it. " +
      "Full white at this brightness could draw about <b>" + fullWhiteWatts.toFixed(1) + " W</b> (panel rated " + modelInfo.watts.toFixed(1) + " W at full brightness).";
    if (supplyWatts > 0 && fullWhiteWatts > supplyWatts) {
      supplyHintHtml += "<br><span class='warn-text'>That's more than the " + supplyWatts.toFixed(1) + " W supply: bright pictures could brown out the board. " +
        "Lower the brightness to " + Math.max(0, Math.floor((supplyWatts - idleWatts) / Math.max(0.1, modelInfo.watts - idleWatts) * 100)) + "% or less, or use a bigger supply.</span>";
    }
    byId("supplyHint").innerHTML = supplyHintHtml;
  }
  byId("spectrumGainValue").textContent = byId("spectrumGain").value;
  byId("eyeColorValue").textContent = byId("eyeColor").value;
  const eyeStyleHints = [
    "The original eyes: an almond shape with quick, curious glances.",
    "Big round eyes under heavy lids, long lashes and mauve shadow, with slow, knowing looks.",
    "Almond eyes with thick lapis liner, a winged flick, a gold line and blue shadow.",
    "Half-closed sultry lids, smoky shadow and long lashes, with slow blinks and the odd wink.",
    "Big round cartoon eyes with huge pupils, a squash-and-stretch blink and the odd startled stare."
  ];
  byId("eyeStyleHint").textContent = eyeStyleHints[Number(byId("eyeStyle").value)] || "";
  updateSavebar();
}

// ---------- load / save ----------
async function loadSettings() {
  const response = await api("/api/settings");
  schema = response.schema;
  meta = response.meta;
  savedSettings = response.settings;
  for (const [key, range] of Object.entries(schema)) {
    const field = form.elements[key];
    if (field && !(field instanceof RadioNodeList) && (field.type === "number" || field.type === "range")) {
      field.min = range.min;
      field.max = range.max;
    }
  }
  if (!byId("panelModel").options.length) {
    meta.panelModels.forEach((modelInfo, modelIndex) => byId("panelModel").add(new Option(modelInfo.name, modelIndex)));
    meta.panelDrivers.forEach((driverName, driverIndex) => byId("panelDriver").add(new Option(driverName, driverIndex)));
    (meta.panelDecoders || []).forEach((decoderName, decoderIndex) => byId("panelDecoder").add(new Option(decoderName, decoderIndex)));
  }
  fillForm(savedSettings);
  byId("footer").textContent = "BD Eyes v" + meta.version + " · " + meta.board + " · By TomTek Designs";
}
async function saveSettings() {
  clearFieldErrors();
  const saveButton = document.querySelector("[data-action=save]");
  saveButton.disabled = true;
  try {
    const result = await post("/api/settings", readForm());
    knownRevision = null;              // our own change: adopt the new revision without a toast
    await loadSettings();
    toast(result.joining ? "Saved — joining " + savedSettings.wifiSsid + "…" : "Saved" + (result.rebootRequired ? " — reboot to apply" : ""));
    if (result.joining) {
      // the setup network closes as soon as the board joins: say where to find it next
      byId("setupBannerText").textContent = "Joining " + savedSettings.wifiSsid + "… When it connects this setup network closes. " +
        "Connect this device to " + savedSettings.wifiSsid + " and open " + newAddressAfterReboot() +
        " (the panel shows its new address too).";
    }
    if (result.rebootRequired) {
      byId("rebootBanner").classList.add("visible");
      byId("rebootBannerText").textContent = "Saved. These changes take effect after a reboot: " + result.rebootKeys.join(", ") + ".";
    }
    pollStatus();
  } catch (saveError) {
    if (saveError.body && saveError.body.fields) showFieldErrors(saveError.body.fields);
    toast(saveError.message, true);
  } finally {
    saveButton.disabled = false;
  }
}
function newAddressAfterReboot() {
  if (!savedSettings) return location.origin;
  if (!savedSettings.useDhcp && savedSettings.staticIp) return "http://" + savedSettings.staticIp + "/";
  return "http://" + (savedSettings.hostname || meta.defaultHostname || "bdeyes") + ".local/";
}
function showRebootOverlay(title) {
  byId("overlayTitle").textContent = title;
  const newAddress = newAddressAfterReboot();
  const sameHost = newAddress.indexOf(location.host) >= 0;
  byId("overlayText").innerHTML = "This page reloads when the board is back." +
    (sameHost ? "" : "<br>If the address changed, open <a href='" + newAddress + "'>" + newAddress + "</a>");
  byId("overlay").classList.add("visible");
  waitingForReboot = true;
  lastStatusOkMs = 0;
}
async function rebootNode() {
  if (!confirm("Reboot this board now? The panel goes dark for a few seconds.")) return;
  try { await post("/api/reboot"); showRebootOverlay("Rebooting…"); } catch (rebootError) { toast(rebootError.message, true); }
}
async function factoryReset() {
  const answer = prompt("Factory reset erases every setting (WiFi and addresses too) and restores the factory defaults.\nImages and logos are kept.\nType RESET to confirm.");
  if (answer !== "RESET") return;
  try { await post("/api/factory-reset"); showRebootOverlay("Resetting…"); } catch (resetError) { toast(resetError.message, true); }
}
function importSettings(file) {
  const reader = new FileReader();
  reader.onload = () => {
    try {
      const parsed = JSON.parse(reader.result);
      const values = parsed.settings || parsed;
      delete values.wifiPassword;
      fillForm(Object.assign({}, savedSettings, values));
      toast("Imported — review and press Save");
    } catch (importError) { toast("Not a settings file: " + importError.message, true); }
  };
  reader.readAsText(file);
}
function uploadFirmware(file) {
  if (!file) return;
  if (!/\.bin$/i.test(file.name)) { toast("Choose a .bin file", true); return; }
  if (/merged/i.test(file.name)) { toast("Use the plain .bin, not the merged one", true); return; }
  if (!confirm("Upload " + file.name + " (" + Math.round(file.size / 1024) + " KB) and reboot?")) return;
  const progress = byId("firmwareProgress"), progressBar = progress.firstElementChild, hint = byId("firmwareHint");
  progress.style.display = "block";
  progressBar.style.width = "0";
  hint.textContent = "Uploading…";
  const formData = new FormData();
  formData.append("firmware", file, file.name);
  const request = new XMLHttpRequest();
  request.open("POST", "/api/firmware?size=" + file.size);
  request.upload.onprogress = (event) => {
    if (!event.lengthComputable) return;
    const percent = Math.round(event.loaded / event.total * 100);
    progressBar.style.width = percent + "%";
    hint.textContent = "Uploading… " + percent + "%";
  };
  request.onload = () => {
    let reply = {};
    try { reply = JSON.parse(request.responseText); } catch (parseError) { reply = {}; }
    if (request.status === 200 && reply.ok) {
      hint.textContent = "Done. Rebooting into the new firmware…";
      showRebootOverlay("Installing firmware…");
    } else {
      hint.textContent = "Failed: " + (reply.error || ("HTTP " + request.status));
      toast(hint.textContent, true);
    }
  };
  request.onerror = () => { hint.textContent = "Upload failed (connection lost)"; toast(hint.textContent, true); };
  request.send(formData);
}
// Scans for WiFi networks and offers them in the SSID box
async function scanWifiNetworks() {
  toast("Scanning for WiFi networks…");
  try {
    let result = await api("/api/wifi/scan?start=1");
    for (let attempt = 0; attempt < 12 && result.scanning; attempt++) {
      await new Promise((resolve) => setTimeout(resolve, 1000));
      result = await api("/api/wifi/scan");
    }
    const list = byId("wifiNetworks");
    list.innerHTML = "";
    for (const network of result.networks) {
      const option = document.createElement("option");
      option.value = network.ssid;
      option.label = network.rssi + " dBm" + (network.secure ? "" : " · open");
      list.appendChild(option);
    }
    toast(result.networks.length + " networks found — pick one in the Network box");
    byId("wifiSsid").focus();
  } catch (error) { toast(error.message, true); }
}

document.addEventListener("click", (event) => {
  const actionElement = event.target.closest("[data-action]");
  if (!actionElement) return;
  const action = actionElement.dataset.action;
  if (action === "save") saveSettings();
  else if (action === "discard") { knownRevision = null; loadSettings().then(() => toast("Changes discarded")).catch((error) => toast(error.message, true)); }
  else if (action === "reboot") rebootNode();
  else if (action === "factoryReset") factoryReset();
  else if (action === "wifiScan") scanWifiNetworks();
  else if (action === "wifiForget") {
    if (!confirm("Forget the saved WiFi network? The board reboots.")) return;
    post("/api/wifi/forget").then(() => showRebootOverlay("Rebooting…")).catch((error) => toast(error.message, true));
  }
  else if (action === "testPattern") post("/api/test").then(() => toast("Test pattern for 10 seconds")).catch((error) => toast(error.message, true));
  else if (action === "nextImage") post("/api/next").then(pollStatus).catch((error) => toast(error.message, true));
  else if (action === "espnRefresh") refreshTeamsFromEspn();
  else if (action === "exportSettings") window.location.href = "/api/export";
  else if (action === "import") byId("importFile").click();
});

// ------------------------------------------------------------------
//  .tti helpers + canvas painting
// ------------------------------------------------------------------
function parseTti(fileBuffer) {
  const fileView = new DataView(fileBuffer);
  if (fileBuffer.byteLength < 12) return { frames: [] };
  const magicText = String.fromCharCode(fileView.getUint8(0), fileView.getUint8(1), fileView.getUint8(2), fileView.getUint8(3));
  if (magicText !== "TTI1") return { frames: [] };
  const imageWidth = fileView.getUint16(4, true), imageHeight = fileView.getUint16(6, true);
  const frameTotal = fileView.getUint16(8, true);
  const pixelCount = imageWidth * imageHeight;
  const parsedFrames = [];
  for (let frameNumber = 0; frameNumber < frameTotal; frameNumber++) {
    const framePos = 12 + frameNumber * (4 + pixelCount * 2);
    parsedFrames.push({
      delayMs: fileView.getUint16(framePos, true),
      pixels: new Uint16Array(fileBuffer.slice(framePos + 4, framePos + 4 + pixelCount * 2))
    });
  }
  return { width: imageWidth, height: imageHeight, frames: parsedFrames };
}

function paintPixels(targetCanvas, pixels565, pixelWidth, pixelHeight) {
  if (targetCanvas.width !== pixelWidth) { targetCanvas.width = pixelWidth; targetCanvas.height = pixelHeight; }
  const drawContext = targetCanvas.getContext("2d");
  const paintedImage = drawContext.createImageData(pixelWidth, pixelHeight);
  for (let pixelNumber = 0; pixelNumber < pixels565.length; pixelNumber++) {
    const color565 = pixels565[pixelNumber];
    paintedImage.data[pixelNumber * 4]     = ((color565 >> 11) & 0x1F) << 3;
    paintedImage.data[pixelNumber * 4 + 1] = ((color565 >> 5) & 0x3F) << 2;
    paintedImage.data[pixelNumber * 4 + 2] = (color565 & 0x1F) << 3;
    paintedImage.data[pixelNumber * 4 + 3] = 255;
  }
  drawContext.putImageData(paintedImage, 0, 0);
}

function playFrames(targetCanvas, framesToPlay, pixelWidth, pixelHeight, timerSlot) {
  clearTimeout(timerSlot.timer);
  let playIndex = 0;
  const showNext = () => {
    const frameData = framesToPlay[playIndex];
    if (!frameData) return;
    paintPixels(targetCanvas, frameData.pixels, pixelWidth, pixelHeight);
    if (framesToPlay.length > 1) {
      playIndex = (playIndex + 1) % framesToPlay.length;
      timerSlot.timer = setTimeout(showNext, Math.max(20, frameData.delayMs));
    }
  };
  showNext();
}

function paintCaption(targetCanvas, captionText) {
  targetCanvas.width = panelState.width; targetCanvas.height = panelState.height;
  const drawContext = targetCanvas.getContext("2d");
  drawContext.fillStyle = "#000";
  drawContext.fillRect(0, 0, targetCanvas.width, targetCanvas.height);
  drawContext.fillStyle = "#ffb020";
  drawContext.font = "bold 11px ui-monospace, Menlo, monospace";
  drawContext.textAlign = "center";
  drawContext.textBaseline = "middle";
  drawContext.fillText(captionText, targetCanvas.width / 2, targetCanvas.height / 2);
}

const liveTimerSlot = {};
const previewTimerSlot = {};
let liveLoadedKey = null;

async function loadLivePreview(status) {
  const previewKey = status.activeMode + "|" + status.currentImage + "|" +
    (status.activeMode === 3 ? JSON.stringify(status.game) + status.gameStyle + status.logos.length : "");
  if (previewKey === liveLoadedKey) return;
  liveLoadedKey = previewKey;
  clearTimeout(liveTimerSlot.timer);
  if (status.activeMode !== 0) {
    // Eyes and Spectrum are drawn by the live poller; Game from the status
    if (status.activeMode === 3) drawGamePreview(status);
    return;
  }
  if (!status.currentImage) { paintCaption(byId("liveCanvas"), "No images"); return; }
  const sideSuffix = status.side === 0 ? "_L" : "_R";
  const candidateNames = [status.currentImage + sideSuffix, status.currentImage, status.currentImage + (status.side === 0 ? "_R" : "_L")];
  const fileNames = status.images.map((imageInfo) => imageInfo.name.replace(/\.tti$/, ""));
  const chosenName = candidateNames.find((candidateName) => fileNames.includes(candidateName));
  if (!chosenName) return;
  try {
    const response = await fetch("/api/file?name=" + encodeURIComponent(chosenName));
    const parsedClip = parseTti(await response.arrayBuffer());
    playFrames(byId("liveCanvas"), parsedClip.frames, parsedClip.width, parsedClip.height, liveTimerSlot);
  } catch (previewError) {
    liveLoadedKey = null;
  }
}

// ------------------------------------------------------------------
//  Live previews: the same drawing as the panel firmware, in JavaScript
// ------------------------------------------------------------------
function hexToRgb(hexText) {
  const colorValue = parseInt(String(hexText || "#2c8cff").replace("#", ""), 16);
  return [(colorValue >> 16) & 255, (colorValue >> 8) & 255, colorValue & 255];
}

function livePixels(targetCanvas) {
  if (targetCanvas.width !== panelState.width || targetCanvas.height !== panelState.height) {
    targetCanvas.width = panelState.width;
    targetCanvas.height = panelState.height;
  }
  const drawContext = targetCanvas.getContext("2d");
  return { drawContext, frameImage: drawContext.createImageData(panelState.width, panelState.height) };
}

// Port of EyeStyles.cpp (EYE_LOOKS and drawEye): keep the two in step
const EYE_LOOKS = [
  { name: "Classic", radiusX: 0.47, radiusY: 0.46, shapePower: 2, outerLift: -0.06, irisScale: 1.00, pupilMin: 0.33, pupilMax: 0.57, restLid: 1.00, lowerLid: 0.00, cartoon: false,
    lashCount: 0, lashLength: 0, linerWidth: 0, lowerLinerWidth: 0, liner: [0, 0, 0], wingLength: 0, wingRise: 0, shadowHeight: 0, shadow: [0, 0, 0], accentWidth: 0, accent: [0, 0, 0], lash: [0, 0, 0] },
  { name: "Bette Davis", radiusX: 0.42, radiusY: 0.47, shapePower: 2.6, outerLift: 0.03, irisScale: 1.12, pupilMin: 0.36, pupilMax: 0.55, restLid: 0.64, lowerLid: 0.04, cartoon: false,
    lashCount: 9, lashLength: 0.24, linerWidth: 1.6, lowerLinerWidth: 0, liner: [95, 70, 120], wingLength: 0, wingRise: 0, shadowHeight: 0.24, shadow: [120, 60, 140], accentWidth: 0, accent: [0, 0, 0], lash: [170, 150, 190] },
  { name: "Cleopatra", radiusX: 0.39, radiusY: 0.40, shapePower: 2, outerLift: 0.13, irisScale: 1.00, pupilMin: 0.35, pupilMax: 0.55, restLid: 0.92, lowerLid: 0.00, cartoon: false,
    lashCount: 5, lashLength: 0.11, linerWidth: 2.8, lowerLinerWidth: 1.4, liner: [30, 70, 210], wingLength: 0.11, wingRise: 0.19, shadowHeight: 0.30, shadow: [20, 95, 190], accentWidth: 1.2, accent: [230, 175, 40], lash: [60, 110, 230] },
  { name: "Sexy", radiusX: 0.43, radiusY: 0.43, shapePower: 2, outerLift: 0.07, irisScale: 1.05, pupilMin: 0.46, pupilMax: 0.66, restLid: 0.52, lowerLid: 0.14, cartoon: false,
    lashCount: 10, lashLength: 0.25, linerWidth: 1.6, lowerLinerWidth: 0.8, liner: [80, 30, 90], wingLength: 0.06, wingRise: 0.08, shadowHeight: 0.26, shadow: [175, 40, 125], accentWidth: 0, accent: [0, 0, 0], lash: [200, 140, 200] },
  { name: "Cartoon", radiusX: 0.40, radiusY: 0.47, shapePower: 2, outerLift: 0.00, irisScale: 1.25, pupilMin: 0.62, pupilMax: 0.80, restLid: 1.00, lowerLid: 0.00, cartoon: true,
    lashCount: 0, lashLength: 0, linerWidth: 0, lowerLinerWidth: 0, liner: [0, 0, 0], wingLength: 0, wingRise: 0, shadowHeight: 0, shadow: [0, 0, 0], accentWidth: 0, accent: [0, 0, 0], lash: [0, 0, 0] },
];
// Float maths as float32, like the board, so the preview matches it pixel for pixel
const toFloat = Math.fround;
function pack565(red, green, blue) {
  const clampChannel = (value) => value < 0 ? 0 : (value > 255 ? 255 : Math.trunc(value));
  return ((clampChannel(red) & 0xF8) << 8) | ((clampChannel(green) & 0xFC) << 3) | (clampChannel(blue) >> 3);
}
function scale565(color565, factor) {
  factor = factor < 0 ? 0 : (factor > 1 ? 1 : factor);
  const redPart = Math.trunc(toFloat(((color565 >> 11) & 0x1F) * factor)) & 0xFF;
  const greenPart = Math.trunc(toFloat(((color565 >> 5) & 0x3F) * factor)) & 0xFF;
  const bluePart = Math.trunc(toFloat((color565 & 0x1F) * factor)) & 0xFF;
  return ((redPart << 11) | (greenPart << 5) | bluePart) & 0xFFFF;
}
const clamp01 = (value) => value < 0 ? 0 : (value > 1 ? 1 : value);
function hexTo565(hexText) {
  const value = parseInt(String(hexText || "#000000").replace("#", ""), 16) || 0;
  return pack565((value >> 16) & 255, (value >> 8) & 255, value & 255);
}

// Draw one eye into a Uint16Array of RGB565 pixels (side 0 = Left panel)
function drawEyePixels(framePixels, panelWidth, panelHeight, side, style, gazeX, gazeY, lidOpen, pupilSize, irisColor, winkLid, surprise) {
  const eyeLook = EYE_LOOKS[style] || EYE_LOOKS[0];
  const surpriseAmount = toFloat(surprise / 255);
  const rowScale = toFloat(panelHeight / 48);
  const tiltScale = toFloat(toFloat(panelHeight / 48) * toFloat(96 / panelWidth));
  const centerX = toFloat(panelWidth / 2), centerY = toFloat(panelHeight / 2);
  const radiusX = toFloat(toFloat(panelWidth * toFloat(eyeLook.radiusX)) * toFloat(1 + toFloat(0.06 * surpriseAmount)));
  const radiusY = toFloat(toFloat(panelHeight * toFloat(eyeLook.radiusY)) * toFloat(1 + toFloat(0.08 * surpriseAmount)));
  const irisRadius = toFloat(toFloat(Math.min(toFloat(panelHeight * toFloat(0.31)), toFloat(panelWidth * toFloat(0.24))) * toFloat(eyeLook.irisScale)) *
                     (eyeLook.cartoon ? toFloat(1 - toFloat(0.4 * surpriseAmount)) : 1));
  const pupilMin = toFloat(irisRadius * toFloat(eyeLook.pupilMin)), pupilMax = toFloat(irisRadius * toFloat(eyeLook.pupilMax));
  const gazeRangeX = Math.max(0, toFloat(radiusX - toFloat(irisRadius * toFloat(1.4))));
  const gazeRangeY = Math.max(0, toFloat(radiusY - toFloat(irisRadius * toFloat(eyeLook.cartoon ? 1.05 : 0.85))));
  const sparkleSize = toFloat(Math.max(toFloat(1.4), toFloat(irisRadius * toFloat(0.15))) * (eyeLook.cartoon ? toFloat(1.7) : 1));
  const sparkleShift = toFloat(irisRadius * toFloat(0.33));
  const outward = side === 0 ? -1 : 1;

  let blinkAmount = toFloat(lidOpen / 255);
  if (winkLid < 255) blinkAmount = Math.min(blinkAmount, toFloat(winkLid / 255));
  const irisCenterX = toFloat(centerX + toFloat(toFloat(gazeX / 100) * gazeRangeX));
  const irisCenterY = toFloat(centerY + toFloat(toFloat(gazeY / 100) * gazeRangeY));
  let pupilRadius = toFloat(pupilMin + toFloat(toFloat(pupilMax - pupilMin) * toFloat(pupilSize / 255)));
  pupilRadius = toFloat(pupilRadius + toFloat(toFloat(toFloat(irisRadius * toFloat(0.2)) - pupilRadius) * surpriseAmount));
  const highlightX = toFloat(irisCenterX + toFloat(toFloat(outward * sparkleShift) * toFloat(0.8)));
  const highlightY = toFloat(irisCenterY - sparkleShift);
  const secondHighlightX = toFloat(irisCenterX - toFloat(toFloat(outward * sparkleShift) * toFloat(0.75)));
  const secondHighlightY = toFloat(irisCenterY + toFloat(sparkleShift * toFloat(0.6)));

  const whiteColor = pack565(210, 210, 205), lidShade = pack565(110, 110, 120), sparkleColor = pack565(255, 255, 255);
  const linerColor = pack565(...eyeLook.liner), accentColor = pack565(...eyeLook.accent), lashColor = pack565(...eyeLook.lash);
  const lidAmount = eyeLook.cartoon ? 1 : toFloat(toFloat(eyeLook.restLid) * blinkAmount);
  const squash = eyeLook.cartoon ? Math.max(blinkAmount, toFloat(0.07)) : 1;
  const upperReach = toFloat(radiusY * lidAmount);
  const lowerReach = Math.min(toFloat(toFloat(toFloat(radiusY * toFloat(1 - toFloat(eyeLook.lowerLid))) * toFloat(toFloat(0.35) + toFloat(toFloat(0.65) * blinkAmount)))), radiusY);
  const linerPixels = toFloat(toFloat(eyeLook.linerWidth) * rowScale);
  const accentPixels = toFloat(toFloat(eyeLook.accentWidth) * rowScale);
  const lowerLinerPixels = toFloat(toFloat(eyeLook.lowerLinerWidth) * rowScale);
  const shadowPixels = toFloat(toFloat(eyeLook.shadowHeight) * panelHeight);

  const columnEdge = new Float32Array(panelWidth), columnTop = new Float32Array(panelWidth), columnBottom = new Float32Array(panelWidth);
  const columnEyeTop = new Float32Array(panelWidth), columnOuter = new Float32Array(panelWidth);
  for (let columnIndex = 0; columnIndex < panelWidth; columnIndex++) {
    const pixelX = toFloat(columnIndex + 0.5);
    const outerAmount = toFloat(toFloat(outward * toFloat(pixelX - centerX)) / radiusX);
    const absoluteAmount = Math.abs(outerAmount);
    let edgeHalfHeight = 0;
    if (absoluteAmount < 1) {
      edgeHalfHeight = eyeLook.shapePower === 2 ? toFloat(Math.sqrt(toFloat(1 - toFloat(absoluteAmount * absoluteAmount))))
        : toFloat(Math.pow(toFloat(1 - toFloat(Math.pow(absoluteAmount, toFloat(eyeLook.shapePower)))), toFloat(1 / toFloat(eyeLook.shapePower))));
    }
    const lift = toFloat(toFloat(toFloat(outerAmount * radiusX) * toFloat(eyeLook.outerLift)) * tiltScale);
    columnEdge[columnIndex] = edgeHalfHeight;
    columnOuter[columnIndex] = outerAmount;
    columnEyeTop[columnIndex] = toFloat(toFloat(centerY - lift) - toFloat(radiusY * edgeHalfHeight));
    columnTop[columnIndex] = toFloat(toFloat(centerY - lift) - toFloat(upperReach * edgeHalfHeight));
    columnBottom[columnIndex] = toFloat(toFloat(centerY - toFloat(lift * toFloat(0.3))) + toFloat(lowerReach * edgeHalfHeight));
  }
  const wingStartX = toFloat(centerX + toFloat(toFloat(outward * radiusX) * toFloat(0.97)));
  const wingStartY = toFloat(toFloat(centerY - toFloat(toFloat(radiusX * toFloat(eyeLook.outerLift)) * tiltScale)) - toFloat(0.5));
  const wingEndX = toFloat(wingStartX + toFloat(outward * toFloat(toFloat(eyeLook.wingLength) * panelWidth)));
  const wingEndY = toFloat(wingStartY - toFloat(toFloat(eyeLook.wingRise) * panelHeight));

  for (let rowIndex = 0; rowIndex < panelHeight; rowIndex++) {
    const pixelY = toFloat(rowIndex + 0.5);
    for (let columnIndex = 0; columnIndex < panelWidth; columnIndex++) {
      const pixelX = toFloat(columnIndex + 0.5);
      const edgeHalfHeight = columnEdge[columnIndex];
      let pixelColor = 0;
      if (eyeLook.cartoon) {
        const sampleY = toFloat(centerY + toFloat(toFloat(pixelY - centerY) / squash));
        if (edgeHalfHeight > toFloat(0.05) && Math.abs(toFloat(sampleY - centerY)) <= toFloat(radiusY * edgeHalfHeight)) {
          const irisDistance = toFloat(Math.hypot(toFloat(pixelX - irisCenterX), toFloat(sampleY - irisCenterY)));
          if (toFloat(Math.hypot(toFloat(pixelX - highlightX), toFloat(sampleY - highlightY))) < sparkleSize ||
              toFloat(Math.hypot(toFloat(pixelX - secondHighlightX), toFloat(sampleY - secondHighlightY))) < toFloat(sparkleSize * toFloat(0.5))) pixelColor = sparkleColor;
          else if (irisDistance < pupilRadius) pixelColor = 0;
          else if (irisDistance < irisRadius) pixelColor = scale565(irisColor, toFloat(0.9));
          else pixelColor = whiteColor;
        }
        framePixels[rowIndex * panelWidth + columnIndex] = pixelColor;
        continue;
      }
      const topEdge = columnTop[columnIndex], bottomEdge = columnBottom[columnIndex];
      if (lidAmount > toFloat(0.02) && edgeHalfHeight > toFloat(0.05) && pixelY >= topEdge && pixelY <= bottomEdge) {
        const irisDistance = toFloat(Math.hypot(toFloat(pixelX - irisCenterX), toFloat(pixelY - irisCenterY)));
        const highlightDistance = toFloat(Math.hypot(toFloat(pixelX - highlightX), toFloat(pixelY - highlightY)));
        if (highlightDistance < sparkleSize) pixelColor = sparkleColor;
        else if (irisDistance < pupilRadius) pixelColor = 0;
        else if (irisDistance < irisRadius) {
          const rimShade = toFloat(1 - toFloat(toFloat(0.55) * toFloat(toFloat(irisDistance - pupilRadius) / toFloat(irisRadius - pupilRadius))));
          const spokeShade = toFloat(toFloat(0.85) + toFloat(toFloat(0.15) * toFloat(Math.sin(toFloat(toFloat(Math.atan2(toFloat(pixelY - irisCenterY), toFloat(pixelX - irisCenterX))) * 9)))));
          pixelColor = scale565(irisColor, toFloat(toFloat(rimShade * spokeShade) + toFloat(0.25)));
        } else pixelColor = toFloat(pixelY - topEdge) < 2.5 ? lidShade : whiteColor;
      } else if (edgeHalfHeight > toFloat(0.02)) {
        const outerAmount = columnOuter[columnIndex];
        const heightAboveLid = toFloat(topEdge - pixelY);
        const linerHere = toFloat(linerPixels * toFloat(toFloat(0.45) + toFloat(toFloat(0.55) * clamp01(toFloat(toFloat(outerAmount + 1) * toFloat(0.5))))));
        if (heightAboveLid > 0 && heightAboveLid <= linerHere) {
          pixelColor = (lidAmount < toFloat(0.2) && eyeLook.lashCount > 0) ? lashColor : linerColor;
        } else if (accentPixels > 0 && outerAmount > toFloat(-0.6) && heightAboveLid > linerHere && heightAboveLid <= toFloat(linerHere + accentPixels)) {
          pixelColor = accentColor;
        } else if (lowerLinerPixels > 0 && outerAmount > toFloat(-0.7) && pixelY > bottomEdge && toFloat(pixelY - bottomEdge) <= lowerLinerPixels) {
          pixelColor = linerColor;
        } else if (shadowPixels > 0 && heightAboveLid > 0) {
          const shadowTop = toFloat(columnEyeTop[columnIndex] - toFloat(shadowPixels * toFloat(toFloat(0.6) + toFloat(toFloat(0.4) * edgeHalfHeight))));
          if (pixelY >= shadowTop) {
            const fade = clamp01(toFloat(toFloat(pixelY - shadowTop) / Math.max(1, toFloat(topEdge - shadowTop))));
            const strength = toFloat(toFloat(0.25) + toFloat(toFloat(0.75) * fade));
            pixelColor = pack565(toFloat(eyeLook.shadow[0] * strength), toFloat(eyeLook.shadow[1] * strength), toFloat(eyeLook.shadow[2] * strength));
          }
        }
      }
      if (eyeLook.wingLength > 0 && pixelColor === 0) {
        const deltaX = toFloat(wingEndX - wingStartX), deltaY = toFloat(wingEndY - wingStartY);
        const lengthSquared = toFloat(toFloat(deltaX * deltaX) + toFloat(deltaY * deltaY));
        const along = lengthSquared > 0 ? clamp01(toFloat(toFloat(toFloat(toFloat(pixelX - wingStartX) * deltaX) + toFloat(toFloat(pixelY - wingStartY) * deltaY)) / lengthSquared)) : 0;
        const nearestX = toFloat(wingStartX + toFloat(deltaX * along)), nearestY = toFloat(wingStartY + toFloat(deltaY * along));
        const wingDistance = toFloat(Math.hypot(toFloat(pixelX - nearestX), toFloat(pixelY - nearestY)));
        if (wingDistance < toFloat(toFloat(linerPixels * toFloat(0.55)) * toFloat(toFloat(1.15) - toFloat(toFloat(0.9) * along)))) pixelColor = linerColor;
      }
      framePixels[rowIndex * panelWidth + columnIndex] = pixelColor;
    }
  }
  if (eyeLook.lashCount > 0) {
    const lidClosed = lidAmount < toFloat(0.2);
    for (let lashIndex = 0; lashIndex < eyeLook.lashCount; lashIndex++) {
      const spot = toFloat(toFloat(lashIndex + 0.5) / eyeLook.lashCount);
      const outerAmount = toFloat(toFloat(-0.3) + toFloat(toFloat(1.22) * spot));
      const baseX = toFloat(centerX + toFloat(toFloat(outward * outerAmount) * radiusX));
      const baseColumn = Math.trunc(baseX);
      if (baseColumn < 0 || baseColumn >= panelWidth) continue;
      let baseY = toFloat(columnTop[baseColumn] - toFloat(linerPixels * toFloat(toFloat(0.45) + toFloat(toFloat(0.55) * clamp01(toFloat(toFloat(outerAmount + 1) * toFloat(0.5)))))));
      const lean = toFloat(toFloat(0.2) + toFloat(toFloat(0.75) * spot));
      const lashLength = toFloat(toFloat(toFloat(toFloat(eyeLook.lashLength) * panelHeight) * toFloat(toFloat(0.55) + toFloat(toFloat(0.45) * spot))) *
                         (lidClosed ? toFloat(0.6) : toFloat(toFloat(0.4) + toFloat(toFloat(0.6) * lidAmount))));
      const stepX = toFloat(outward * toFloat(Math.sin(lean))), stepY = lidClosed ? toFloat(Math.cos(lean)) : toFloat(-toFloat(Math.cos(lean)));
      if (lidClosed) baseY = toFloat(columnTop[baseColumn] + toFloat(0.5));
      for (let distance = toFloat(0.5); distance <= lashLength; distance = toFloat(distance + toFloat(0.45))) {
        const lashColumn = Math.trunc(toFloat(baseX + toFloat(stepX * distance)));
        const lashRow = Math.trunc(toFloat(baseY + toFloat(stepY * distance)));
        if (lashColumn < 0 || lashColumn >= panelWidth || lashRow < 0 || lashRow >= panelHeight) break;
        if (framePixels[lashRow * panelWidth + lashColumn] !== whiteColor) framePixels[lashRow * panelWidth + lashColumn] = lashColor;
      }
    }
  }
}

// Live preview of the eyes, drawn with the same code as the panel
function drawEyes(targetCanvas, pose, side) {
  const { drawContext, frameImage } = livePixels(targetCanvas);
  const panelWidth = panelState.width, panelHeight = panelState.height;
  const framePixels = new Uint16Array(panelWidth * panelHeight);
  const winkingHere = pose.winkSide === side + 1;
  // each eye turns in by the vergence (following someone close): Left eye right, Right eye left
  const eyeGazeX = Math.max(-100, Math.min(100, Math.round(pose.gazeX + (side === 0 ? 1 : -1) * (pose.vergence || 0))));
  drawEyePixels(framePixels, panelWidth, panelHeight, side, pose.style || 0, eyeGazeX, Math.round(pose.gazeY),
                pose.lid, pose.pupil, hexTo565(pose.eyeColor), winkingHere ? pose.winkLid : 255, pose.surprise || 0);
  const pixelBytes = frameImage.data;
  for (let pixelNumber = 0; pixelNumber < framePixels.length; pixelNumber++) {
    const color565 = framePixels[pixelNumber];
    pixelBytes[pixelNumber * 4] = ((color565 >> 11) & 0x1F) << 3;
    pixelBytes[pixelNumber * 4 + 1] = ((color565 >> 5) & 0x3F) << 2;
    pixelBytes[pixelNumber * 4 + 2] = (color565 & 0x1F) << 3;
    pixelBytes[pixelNumber * 4 + 3] = 255;
  }
  drawContext.putImageData(frameImage, 0, 0);
}

// Port of SpectrumMode::update
const spectrumState = { barLevels: [], peakLevels: [], peakHeldUntil: [] };
// Same flag as FlagMode.cpp: 1.9 : 1, 13 stripes, canton 2/5 long and 7 stripes deep, 50 stars
const FLAG_COLOURS = { red: [200, 16, 46], white: [230, 230, 230], blue: [10, 40, 160] };
function drawFlag(targetCanvas, clockMs, wave) {
  const { drawContext, frameImage } = livePixels(targetCanvas);
  const panelWidth = panelState.width, panelHeight = panelState.height, pixelBytes = frameImage.data;
  for (let byteOffset = 3; byteOffset < pixelBytes.length; byteOffset += 4) pixelBytes[byteOffset] = 255;
  const flagWidth = Math.min(panelWidth, Math.round(panelHeight * 1.9));
  const flagHeight = Math.min(panelHeight, Math.round(flagWidth / 1.9));
  const flagLeft = Math.floor((panelWidth - flagWidth) / 2), flagTop = Math.floor((panelHeight - flagHeight) / 2);
  const cantonWidth = Math.round(flagWidth * 0.4), cantonHeight = Math.round(flagHeight * 7 / 13);
  const starAt = new Set();
  for (let starRow = 0; starRow < 9; starRow++) {
    const starY = Math.floor(cantonHeight * (starRow + 1) / 10);
    for (let starIndex = 0; starIndex < (starRow % 2 === 0 ? 6 : 5); starIndex++) {
      starAt.add(Math.floor(cantonWidth * (starRow % 2 === 0 ? 2 * starIndex + 1 : 2 * starIndex + 2) / 12) + "," + starY);
    }
  }
  const timePhase = (clockMs % 1600) / 1600, waveAmplitude = flagHeight / 34;
  for (let flagColumn = 0; flagColumn < flagWidth; flagColumn++) {
    const flyFraction = flagColumn / flagWidth;
    const phase = 2 * Math.PI * (flyFraction * 1.3 - timePhase);
    const rowOffset = wave ? Math.round(waveAmplitude * flyFraction * Math.sin(phase)) : 0;
    const shade = wave ? 0.91 + 0.09 * flyFraction * Math.cos(phase) : 1;
    for (let flagRow = 0; flagRow < flagHeight; flagRow++) {
      const sourceRow = flagRow - rowOffset;
      if (sourceRow < 0 || sourceRow >= flagHeight) continue;
      let colour;
      if (flagColumn < cantonWidth && sourceRow < cantonHeight) colour = starAt.has(flagColumn + "," + sourceRow) ? FLAG_COLOURS.white : FLAG_COLOURS.blue;
      else colour = Math.floor(sourceRow * 13 / flagHeight) % 2 === 0 ? FLAG_COLOURS.red : FLAG_COLOURS.white;
      const byteOffset = ((flagTop + flagRow) * panelWidth + flagLeft + flagColumn) * 4;
      pixelBytes[byteOffset] = Math.floor(colour[0] * shade); pixelBytes[byteOffset + 1] = Math.floor(colour[1] * shade);
      pixelBytes[byteOffset + 2] = Math.floor(colour[2] * shade);
    }
  }
  drawContext.putImageData(frameImage, 0, 0);
}

function drawSpectrum(targetCanvas, liveData) {
  const { drawContext, frameImage } = livePixels(targetCanvas);
  const panelWidth = panelState.width, panelHeight = panelState.height;
  const pixelBytes = frameImage.data;
  for (let byteOffset = 3; byteOffset < pixelBytes.length; byteOffset += 4) pixelBytes[byteOffset] = 255;
  const bandCount = liveData.bands.length || 24;
  const barCount = Math.min(bandCount, Math.floor(panelWidth / 4));
  const firstBarLeft = Math.floor((panelWidth - barCount * 4) / 2);
  const drawMirrored = liveData.mirror && liveData.side === 0;
  const nowMs = performance.now();
  const setPixel = (columnIndex, rowIndex, rgbColor) => {
    const byteOffset = (rowIndex * panelWidth + columnIndex) * 4;
    pixelBytes[byteOffset] = rgbColor[0]; pixelBytes[byteOffset + 1] = rgbColor[1]; pixelBytes[byteOffset + 2] = rgbColor[2];
  };
  for (let barIndex = 0; barIndex < barCount; barIndex++) {
    const firstBand = Math.floor(barIndex * bandCount / barCount);
    const lastBand = Math.floor((barIndex + 1) * bandCount / barCount) - 1;
    let newLevel = 0;
    for (let bandIndex = firstBand; bandIndex <= lastBand; bandIndex++) newLevel = Math.max(newLevel, (liveData.bands[bandIndex] || 0) / 100);
    const barLevel = Math.max(newLevel, (spectrumState.barLevels[barIndex] || 0) - 0.06);
    spectrumState.barLevels[barIndex] = barLevel;
    if (barLevel >= (spectrumState.peakLevels[barIndex] || 0)) {
      spectrumState.peakLevels[barIndex] = barLevel;
      spectrumState.peakHeldUntil[barIndex] = nowMs + 450;
    } else if (nowMs > spectrumState.peakHeldUntil[barIndex]) {
      spectrumState.peakLevels[barIndex] = Math.max(0, spectrumState.peakLevels[barIndex] - 0.02);
    }
    const slotIndex = drawMirrored ? barCount - 1 - barIndex : barIndex;
    const barLeft = firstBarLeft + slotIndex * 4 + (drawMirrored ? 1 : 0);
    const barHeight = Math.round(barLevel * panelHeight);
    for (let heightIndex = 0; heightIndex < barHeight; heightIndex++) {
      const heightFraction = heightIndex / panelHeight;
      const barColor = heightFraction < 0.55 ? [47, 191, 91] : heightFraction < 0.8 ? [255, 154, 60] : [229, 72, 77];
      for (let columnOffset = 0; columnOffset < 3; columnOffset++) setPixel(barLeft + columnOffset, panelHeight - 1 - heightIndex, barColor);
    }
    if (spectrumState.peakLevels[barIndex] > 0.02) {
      const peakRow = panelHeight - 1 - Math.round(spectrumState.peakLevels[barIndex] * (panelHeight - 1));
      for (let columnOffset = 0; columnOffset < 3; columnOffset++) setPixel(barLeft + columnOffset, peakRow, [230, 230, 230]);
    }
  }
  drawContext.putImageData(frameImage, 0, 0);
  if (!liveData.audio) {
    drawContext.fillStyle = "#ffb020";
    drawContext.font = "bold 9px ui-monospace, Menlo, monospace";
    drawContext.textAlign = "center";
    drawContext.textBaseline = "middle";
    drawContext.fillText("No audio", panelWidth / 2, panelHeight / 2);
  }
}

// Scoreboard preview: a pixel-for-pixel copy of GameMode::drawScoreboard,
// with the same 5x7 and TomThumb fonts the panel uses.
const FONT_5X7 = "000000000000005f00000007000700147f147f14242a7f2a12231308646236495620500008070300001c2241000041221c002a1c7f1c2a08083e080800807030000808080808000060600020100804023e5149453e00427f400072494949462141494d331814127f1027454545393c4a49493141211109073649494936464949291e0000140000004034000000081422411414141414004122140802015909063e415d594e7c1211127c7f494949363e414141227f4141413e7f494949417f090909013e414151737f0808087f00417f41002040413f017f081422417f404040407f021c027f7f0408107f3e4141413e7f090909063e4151215e7f09192946264949493203017f01033f4040403f1f2040201f3f4038403f631408146303047804036159494d43007f4141410204081020004141417f04020102044040404040000307080020545478407f284444383844444428384444287f385454541800087e090218a4a49c787f0804047800447d40002040403d007f1028440000417f40007c047804787c080404783844444438fc1824241818242418fc7c08040408485454542404043f44243c4040207c1c2040201c3c4030403c44281028444c9090907c4464544c440008364100000077000000413608000201020402";
const TOM_THUMB_BITMAP = "00e8b4befa79e48542dbd6c06a409580aa805d0060e080254876dc7540c54ec51cb792f31c73dee548f7def79ca0462a22e38088a8e50457c657dad75c7246d6dcf3cef3c873d6b7dae92e24d4b75a924ebfdabffa56d4d74856f6d7ea711ce924b6d6b6a4b7fab55ab524e54ef24e8880e49e54e090cef09adc72302ed677302ba477949adab8209a80976ac92effd0d6d056a0d6e876b2724079e05d26b6b0b7a0bff0a950b594ef706a26d8c8ac78";
const TOM_THUMB_GLYPHS = [[0,1,1,2,0,-5],[1,1,5,2,0,-5],[2,3,2,4,0,-5],[3,3,5,4,0,-5],[5,3,5,4,0,-5],[7,3,5,4,0,-5],[9,3,5,4,0,-5],[11,1,2,2,0,-5],[12,2,5,3,0,-5],[14,2,5,3,0,-5],[16,3,3,4,0,-5],[18,3,3,4,0,-4],[20,2,2,3,0,-2],[21,3,1,4,0,-3],[22,1,1,2,0,-1],[23,3,5,4,0,-5],[25,3,5,4,0,-5],[27,2,5,3,0,-5],[29,3,5,4,0,-5],[31,3,5,4,0,-5],[33,3,5,4,0,-5],[35,3,5,4,0,-5],[37,3,5,4,0,-5],[39,3,5,4,0,-5],[41,3,5,4,0,-5],[43,3,5,4,0,-5],[45,1,3,2,0,-4],[46,2,4,3,0,-4],[47,3,5,4,0,-5],[49,3,3,4,0,-4],[51,3,5,4,0,-5],[53,3,5,4,0,-5],[55,3,5,4,0,-5],[57,3,5,4,0,-5],[59,3,5,4,0,-5],[61,3,5,4,0,-5],[63,3,5,4,0,-5],[65,3,5,4,0,-5],[67,3,5,4,0,-5],[69,3,5,4,0,-5],[71,3,5,4,0,-5],[73,3,5,4,0,-5],[75,3,5,4,0,-5],[77,3,5,4,0,-5],[79,3,5,4,0,-5],[81,3,5,4,0,-5],[83,3,5,4,0,-5],[85,3,5,4,0,-5],[87,3,5,4,0,-5],[89,3,5,4,0,-5],[91,3,5,4,0,-5],[93,3,5,4,0,-5],[95,3,5,4,0,-5],[97,3,5,4,0,-5],[99,3,5,4,0,-5],[101,3,5,4,0,-5],[103,3,5,4,0,-5],[105,3,5,4,0,-5],[107,3,5,4,0,-5],[109,3,5,4,0,-5],[111,3,3,4,0,-4],[113,3,5,4,0,-5],[115,3,2,4,0,-5],[116,3,1,4,0,-1],[117,2,2,3,0,-5],[118,3,4,4,0,-4],[120,3,5,4,0,-5],[122,3,4,4,0,-4],[124,3,5,4,0,-5],[126,3,4,4,0,-4],[128,3,5,4,0,-5],[130,3,5,4,0,-4],[132,3,5,4,0,-5],[134,1,5,2,0,-5],[135,3,6,4,0,-5],[138,3,5,4,0,-5],[140,3,5,4,0,-5],[142,3,4,4,0,-4],[144,3,4,4,0,-4],[146,3,4,4,0,-4],[148,3,5,4,0,-4],[150,3,5,4,0,-4],[152,3,4,4,0,-4],[154,3,4,4,0,-4],[156,3,5,4,0,-5],[158,3,4,4,0,-4],[160,3,4,4,0,-4],[162,3,4,4,0,-4],[164,3,4,4,0,-4],[166,3,5,4,0,-4],[168,3,4,4,0,-4],[170,3,5,4,0,-5],[172,1,5,2,0,-5],[173,3,5,4,0,-5],[175,3,2,4,0,-5]];
const tomThumbBits = Uint8Array.from(TOM_THUMB_BITMAP.match(/../g), (hexByte) => parseInt(hexByte, 16));
const font5x7Bytes = Uint8Array.from(FONT_5X7.match(/../g), (hexByte) => parseInt(hexByte, 16));
const GAME_STATUS_NAMES = ["no game", "Pregame", "Game Live", "Final", "Red Zone", "Touchdown", "Score"];
const GAME_STATUS = { none: 0, pregame: 1, live: 2, final: 3, redZone: 4, touchdown: 5, score: 6 };
const SCROLL_STEP_MS = 60, SCROLL_GAP = 16;

function rgb565(red, green, blue) { return ((red & 0xF8) << 8) | ((green & 0xFC) << 3) | (blue >> 3); }

function makeFrame(frameWidth, frameHeight) {
  return { width: frameWidth, height: frameHeight, pixels: new Uint16Array(frameWidth * frameHeight) };
}
function setFramePixel(frame, pixelX, pixelY, color) {
  if (pixelX < 0 || pixelY < 0 || pixelX >= frame.width || pixelY >= frame.height) return;
  frame.pixels[pixelY * frame.width + pixelX] = color;
}
function textWidth5x7(text, size) { return text ? text.length * 6 * size - size : 0; }
function smallTextWidth(text) {
  let totalWidth = 0;
  for (const character of text) {
    const glyph = TOM_THUMB_GLYPHS[character.charCodeAt(0) - 32];
    if (glyph) totalWidth += glyph[3];
  }
  return totalWidth;
}
function drawText5x7(frame, text, leftX, topY, size, color) {
  let cursorX = leftX;
  for (const character of text) {
    const charCode = character.charCodeAt(0);
    if (charCode >= 32 && charCode <= 126) {
      for (let column = 0; column < 5; column++) {
        const columnBits = font5x7Bytes[(charCode - 32) * 5 + column];
        for (let row = 0; row < 8; row++) {
          if (!(columnBits & (1 << row))) continue;
          for (let blockY = 0; blockY < size; blockY++)
            for (let blockX = 0; blockX < size; blockX++)
              setFramePixel(frame, cursorX + column * size + blockX, topY + row * size + blockY, color);
        }
      }
    }
    cursorX += 6 * size;
  }
}
function drawSmallText(frame, text, leftX, topY, color) {
  const baselineY = topY + 5;
  let cursorX = leftX;
  for (const character of text) {
    const glyph = TOM_THUMB_GLYPHS[character.charCodeAt(0) - 32];
    if (!glyph) continue;
    const [bitmapOffset, glyphWidth, glyphHeight, xAdvance, xOffset, yOffset] = glyph;
    let bitIndex = 0;
    for (let row = 0; row < glyphHeight; row++) {
      for (let column = 0; column < glyphWidth; column++, bitIndex++) {
        const glyphByte = tomThumbBits[bitmapOffset + (bitIndex >> 3)];
        if (glyphByte & (0x80 >> (bitIndex & 7))) setFramePixel(frame, cursorX + xOffset + column, baselineY + yOffset + row, color);
      }
    }
    cursorX += xAdvance;
  }
}
function drawFittedText(frame, text, areaLeft, areaWidth, topY, smallFont, size, color, nowMs) {
  if (!text) return;
  const fullWidth = smallFont ? smallTextWidth(text) : textWidth5x7(text, size);
  const drawOne = (leftX) => smallFont ? drawSmallText(frame, text, leftX, topY, color) : drawText5x7(frame, text, leftX, topY, size, color);
  if (fullWidth <= areaWidth) { drawOne(areaLeft + Math.floor((areaWidth - fullWidth) / 2)); return; }
  const offset = Math.floor(nowMs / SCROLL_STEP_MS) % (fullWidth + SCROLL_GAP);
  for (let repeatLeft = areaLeft - offset; repeatLeft < areaLeft + areaWidth; repeatLeft += fullWidth + SCROLL_GAP) drawOne(repeatLeft);
}
function drawPossessionArrow(frame, tipX, topY, pointsLeft, color) {
  for (let column = 0; column < 4; column++) {
    const columnX = pointsLeft ? tipX + column : tipX - column;
    for (let row = 3 - column; row <= 3 + column; row++) setFramePixel(frame, columnX, topY + row, color);
  }
}

function infoLineHeight(infoLine) { return infoLine.smallFont ? 5 : 7 * infoLine.size; }
function infoBlockHeight(infoLines) {
  return infoLines.reduce((total, infoLine, lineIndex) => total + infoLineHeight(infoLine) + (lineIndex ? 2 : 0), 0);
}
function makeInfoLine(text, size, colorIndex, smallFont) {
  return { text, secondText: "", smallFont: !!smallFont, size, colorIndex, secondColorIndex: 1 };
}
// Same as fittedTeamName() in GameMode.cpp: the full name if it fits, else the nickname
function fittedTeamName(teamName, areaWidth) {
  if (smallTextWidth(teamName) <= areaWidth) return teamName;
  const lastSpace = teamName.lastIndexOf(" ");
  return lastSpace < 0 ? teamName : teamName.substring(lastSpace + 1);
}
// Same choice as chooseInfoLines() in GameMode.cpp
function chooseInfoLines(teamCode, teamRecord, teamName, scoreText, areaWidth, areaHeight) {
  const nameLine = makeInfoLine(fittedTeamName(teamName, areaWidth + 2), 1, 2, true);   // name line: no margins
  const hasScore = scoreText !== "";
  const bigText = hasScore ? scoreText : teamCode;
  const bigColor = hasScore ? 1 : 0;
  const codeAndRecord = makeInfoLine(teamCode, 1, 0);
  if (teamRecord) codeAndRecord.secondText = (teamCode ? " " : "") + teamRecord;
  const sideBySideFits = textWidth5x7(codeAndRecord.text + codeAndRecord.secondText, 1) <= areaWidth;
  for (let bigSize = 3; bigSize >= 2; bigSize--) {
    if (textWidth5x7(bigText, bigSize) > areaWidth) continue;
    const candidate = [makeInfoLine(bigText, bigSize, bigColor)];
    if (hasScore) {
      if (sideBySideFits || !teamRecord) candidate.push(codeAndRecord);
      else candidate.push(makeInfoLine(teamCode, 1, 0), makeInfoLine(teamRecord, 1, 1));
    } else if (teamRecord) {
      candidate.push(makeInfoLine(teamRecord, 1, 1));
    }
    if (teamName) candidate.push(nameLine);
    if (infoBlockHeight(candidate) <= areaHeight) return candidate;
  }
  const smallLines = [];
  if (hasScore) {
    const codeAndScore = makeInfoLine(teamCode, 1, 0);
    codeAndScore.secondText = (teamCode ? " " : "") + scoreText;
    smallLines.push(codeAndScore);
    if (teamRecord && 7 + 2 + 7 + (teamName ? 2 + 5 : 0) <= areaHeight) smallLines.push(makeInfoLine(teamRecord, 1, 1));
  } else {
    smallLines.push(codeAndRecord);
  }
  if (teamName && infoLineHeight(smallLines[0]) + 2 + 5 <= areaHeight) smallLines.push(nameLine);
  return smallLines;
}

function renderScoreboard(frame, status, logoClip, nowMs) {
  const panelWidth = frame.width, panelHeight = frame.height;
  const gameInfo = status.game;
  const isLeftPanel = status.side === 0;
  const isHomeTeam = isLeftPanel;
  const teamCode = (isHomeTeam ? gameInfo.home : gameInfo.away) || "";
  const teamName = (isHomeTeam ? gameInfo.homeName : gameInfo.awayName) || "";
  const teamRecord = (isHomeTeam ? gameInfo.homeRecord : gameInfo.awayRecord) || "";
  const statusText = gameInfo.statusText || "";
  const headerText = isHomeTeam ? "HOME" : "AWAY";
  const logoSize = status.logoSize;
  const headerTop = 1, footerTop = panelHeight - 8, middleTop = 8, middleHeight = panelHeight - 16;
  const infoWidth = panelWidth - logoSize;
  const infoLeft = isLeftPanel ? logoSize : 0;
  const gameStatus = gameInfo.phase;
  const hasPossession = (isHomeTeam && gameInfo.possession === 2) || (!isHomeTeam && gameInfo.possession === 1);
  const showPossession = hasPossession && gameStatus !== GAME_STATUS.pregame && gameStatus !== GAME_STATUS.final && gameStatus !== GAME_STATUS.none;
  const redZoneHere = gameStatus === GAME_STATUS.redZone && hasPossession;
  const redZoneOn = redZoneHere && Math.floor(nowMs / 400) % 2 === 0;
  const showScore = gameStatus !== GAME_STATUS.pregame && gameStatus !== GAME_STATUS.none;
  const teamScore = isHomeTeam ? gameInfo.homeScore : gameInfo.awayScore;
  const infoLines = status.gameStyle === 0
    ? chooseInfoLines(teamCode, teamRecord, teamName, showScore ? String(teamScore || 0) : "", infoWidth - 2, middleHeight) : [];

  const goldColor = rgb565(255, 176, 32), whiteColor = rgb565(235, 235, 235);
  const dimColor = rgb565(140, 140, 150), redColor = rgb565(230, 20, 20);
  const teamColor = (isHomeTeam ? gameInfo.homeColor : gameInfo.awayColor) || 0;
  const headerColor = gameStatus === GAME_STATUS.final ? whiteColor : (redZoneHere ? redColor : (teamColor || goldColor));
  const footerColor = gameStatus === GAME_STATUS.redZone ? redColor : (gameStatus === GAME_STATUS.final ? whiteColor : dimColor);

  frame.pixels.fill(0);
  if (gameStatus === GAME_STATUS.none && !teamCode) {
    drawText5x7(frame, "SCOREBOARD", Math.floor(panelWidth / 2 - textWidth5x7("SCOREBOARD", 1) / 2), Math.floor(panelHeight / 2) - 12, 1, goldColor);
    drawText5x7(frame, "no Q-SYS data", Math.floor(panelWidth / 2 - textWidth5x7("no Q-SYS data", 1) / 2), Math.floor(panelHeight / 2) + 4, 1, dimColor);
    return;
  }
  drawFittedText(frame, headerText, 0, panelWidth, headerTop, false, 1, headerColor, nowMs);
  if (showPossession) {
    const headerHalfWidth = Math.floor(textWidth5x7(headerText, 1) / 2);
    if (isLeftPanel) drawPossessionArrow(frame, Math.floor(panelWidth / 2) + headerHalfWidth + 3, headerTop, true, goldColor);
    else drawPossessionArrow(frame, Math.floor(panelWidth / 2) - headerHalfWidth - 4, headerTop, false, goldColor);
  }
  drawFittedText(frame, statusText, 0, panelWidth, footerTop, false, 1, footerColor, nowMs);

  const logoLeft = status.gameStyle === 1 ? Math.floor((panelWidth - logoSize) / 2) : (isLeftPanel ? 0 : panelWidth - logoSize);
  const logoTop = middleTop + Math.floor((middleHeight - logoSize) / 2);
  if (status.gameStyle === 0) {
    const lineColors = [whiteColor, goldColor, dimColor];
    let lineTop = middleTop + Math.floor((middleHeight - infoBlockHeight(infoLines)) / 2);
    for (const infoLine of infoLines) {
      const fullText = infoLine.text + infoLine.secondText;
      const firstColor = lineColors[infoLine.colorIndex];
      if (!infoLine.secondText || textWidth5x7(fullText, infoLine.size) > infoWidth - 2) {
        const marginWidth = infoLine.smallFont ? 0 : 1;   // the name line has no margins
        drawFittedText(frame, fullText, infoLeft + marginWidth, infoWidth - 2 * marginWidth, lineTop, infoLine.smallFont, infoLine.size, firstColor, nowMs);
      } else {
        const leftX = infoLeft + 1 + Math.floor((infoWidth - 2 - textWidth5x7(fullText, infoLine.size)) / 2);
        drawText5x7(frame, infoLine.text, leftX, lineTop, infoLine.size, firstColor);
        drawText5x7(frame, infoLine.secondText, leftX + textWidth5x7(infoLine.text, infoLine.size) + infoLine.size,
                    lineTop, infoLine.size, lineColors[infoLine.secondColorIndex]);
      }
      lineTop += infoLineHeight(infoLine) + 2;
    }
  }
  for (let row = middleTop; row < middleTop + middleHeight; row++)
    for (let column = logoLeft; column < logoLeft + logoSize; column++) setFramePixel(frame, column, row, 0);
  if (logoClip) {
    const logoPixels = logoClip.frames[0].pixels;
    for (let row = 0; row < logoClip.height; row++)
      for (let column = 0; column < logoClip.width; column++)
        setFramePixel(frame, logoLeft + column, logoTop + row, logoPixels[row * logoClip.width + column]);
  } else if (teamCode) {
    const teamTextSize = textWidth5x7(teamCode, 2) <= logoSize && logoSize >= 24 ? 2 : 1;
    drawText5x7(frame, teamCode, logoLeft + Math.floor(logoSize / 2 - textWidth5x7(teamCode, teamTextSize) / 2),
                logoTop + Math.floor(logoSize / 2) - 4 * teamTextSize, teamTextSize, whiteColor);
  }
  if (redZoneOn) {
    for (let column = 0; column < panelWidth; column++) { setFramePixel(frame, column, 0, redColor); setFramePixel(frame, column, panelHeight - 1, redColor); }
    for (let row = 0; row < panelHeight; row++) { setFramePixel(frame, 0, row, redColor); setFramePixel(frame, panelWidth - 1, row, redColor); }
  }
}

function paintFrame(targetCanvas, frame) {
  targetCanvas.width = frame.width;
  targetCanvas.height = frame.height;
  const drawContext = targetCanvas.getContext("2d");
  const frameImage = drawContext.createImageData(frame.width, frame.height);
  frame.pixels.forEach((color565, pixelNumber) => {
    frameImage.data[pixelNumber * 4] = ((color565 >> 11) & 0x1F) << 3;
    frameImage.data[pixelNumber * 4 + 1] = ((color565 >> 5) & 0x3F) << 2;
    frameImage.data[pixelNumber * 4 + 2] = (color565 & 0x1F) << 3;
    frameImage.data[pixelNumber * 4 + 3] = 255;
  });
  drawContext.putImageData(frameImage, 0, 0);
}

const logoCache = {};
async function loadLogoPixels(teamCode, logoNames) {
  if (!teamCode) return null;
  // try again once a logo with this name has been uploaded
  if (logoCache[teamCode] === null && (logoNames || []).some((logoName) => String(logoName.name || logoName).replace(/\.tti$/, "") === teamCode)) delete logoCache[teamCode];
  if (teamCode in logoCache) return logoCache[teamCode];
  logoCache[teamCode] = null;
  try {
    const response = await fetch("/api/file?kind=logo&name=" + encodeURIComponent(teamCode));
    if (response.ok) {
      const parsedClip = parseTti(await response.arrayBuffer());
      if (parsedClip.frames.length) logoCache[teamCode] = parsedClip;
    }
  } catch (logoError) { /* no logo */ }
  return logoCache[teamCode];
}

// The scoreboard scrolls and pulses, so the preview redraws on a timer
const gamePreviewState = { status: null, logoClip: null, timer: null };
async function drawGamePreview(status) {
  const isHomeTeam = status.side === 0;
  const teamCode = isHomeTeam ? status.game.home : status.game.away;
  const logoClip = await loadLogoPixels(teamCode, status.logos);
  if (status.activeMode !== 3) return;   // mode changed while loading
  gamePreviewState.status = status;
  gamePreviewState.logoClip = logoClip;
  const drawGameFrame = () => {
    if (panelState.activeMode !== 3 || !gamePreviewState.status) {
      clearInterval(gamePreviewState.timer);
      gamePreviewState.timer = null;
      return;
    }
    const frame = makeFrame(panelState.width, panelState.height);
    renderScoreboard(frame, gamePreviewState.status, gamePreviewState.logoClip, performance.now());
    paintFrame(byId("liveCanvas"), frame);
  };
  drawGameFrame();
  if (!gamePreviewState.timer) gamePreviewState.timer = setInterval(drawGameFrame, SCROLL_STEP_MS);
}

// Poll /api/live while Eyes, Spectrum or the Scoreboard is showing; ease the
// eye motion between samples so the preview looks smooth. The Scoreboard is
// read 4 times a second (its data only changes when Q-SYS sends something).
const SCOREBOARD_LIVE_MS = 250;
const liveState = { requestBusy: false, previousPose: null, targetPose: null, sampleTimeMs: 0, latest: null, lastScoreboardMs: 0 };
async function pollLive() {
  if (liveState.requestBusy || document.hidden) return;
  const radarView = !!(latestStatus && latestStatus.radarConnected && panelState.side === 0);
  if (panelState.activeMode !== 1 && panelState.activeMode !== 2 && panelState.activeMode !== 3 && !radarView) return;
  if (panelState.activeMode === 3 || (panelState.activeMode !== 1 && panelState.activeMode !== 2)) {
    if (performance.now() - liveState.lastScoreboardMs < SCOREBOARD_LIVE_MS) return;
    liveState.lastScoreboardMs = performance.now();
  }
  liveState.requestBusy = true;
  try {
    const requestSentMs = performance.now();
    const response = await fetch("/api/live", { cache: "no-store" });
    const liveData = await response.json();
    const answerReceivedMs = performance.now();
    liveState.latest = liveData;
    drawRoom(liveData);
    if (liveData.mode === 1) {
      liveState.previousPose = liveState.targetPose || liveData;
      liveState.targetPose = liveData;
      liveState.sampleTimeMs = answerReceivedMs;
      if (Array.isArray(liveData.eyeSamples)) noteEyeSamples(liveData, requestSentMs, answerReceivedMs);
    } else if (liveData.mode === 2) {
      drawSpectrum(byId("liveCanvas"), liveData);
    } else if (liveData.mode === 3 && liveData.game && latestStatus && latestStatus.activeMode === 3) {
      // newer Scoreboard data than the last status: redraw the preview with it
      latestStatus.game = liveData.game;
      latestStatus.gameStyle = liveData.gameStyle;
      loadLivePreview(latestStatus);
    }
  } catch (liveError) { /* next poll */ }
  liveState.requestBusy = false;
}
// Eyes preview in step with the other board's page: each board sends the poses
// stamped with the Left board's clock and its reading of that clock. The page
// works out the clock from the quickest answers (half the round trip either
// side) and draws the pose from EYE_PREVIEW_DELAY_MS ago, the same moment on
// both boards' pages (the panels themselves run 0.12 s behind Left's clock).
const EYE_PREVIEW_DELAY_MS = 300;
const eyePreview = { samples: [], clockOffsetMs: null, bestRoundTripMs: Infinity, bestNotedAtMs: 0 };
function noteEyeSamples(liveData, requestSentMs, answerReceivedMs) {
  const roundTripMs = answerReceivedMs - requestSentMs;
  // the best (quickest) answer ages by 1 ms a second, so the estimate follows clock drift
  const agedBestMs = eyePreview.bestRoundTripMs + (answerReceivedMs - eyePreview.bestNotedAtMs) / 1000;
  if (eyePreview.clockOffsetMs === null || roundTripMs <= agedBestMs) {
    eyePreview.clockOffsetMs = liveData.eyeClockMs - (requestSentMs + answerReceivedMs) / 2;
    eyePreview.bestRoundTripMs = roundTripMs;
    eyePreview.bestNotedAtMs = answerReceivedMs;
  }
  const newestStampMs = eyePreview.samples.length ? eyePreview.samples[eyePreview.samples.length - 1][0] : -Infinity;
  if (liveData.eyeSamples.length && liveData.eyeSamples[liveData.eyeSamples.length - 1][0] < newestStampMs - 5000) {
    eyePreview.samples = [];   // the Left board restarted: its clock starts again
  }
  for (const sample of liveData.eyeSamples) {
    const lastStampMs = eyePreview.samples.length ? eyePreview.samples[eyePreview.samples.length - 1][0] : -Infinity;
    if (sample[0] > lastStampMs) eyePreview.samples.push(sample);
  }
  if (eyePreview.samples.length > 90) eyePreview.samples.splice(0, eyePreview.samples.length - 90);
}
// Same blending as EyeTimeline::poseAt() in the firmware
function eyePreviewPose(stampMs) {
  const samples = eyePreview.samples;
  const toPose = (sample) => ({ gazeX: sample[1], gazeY: sample[2], lid: sample[3], pupil: sample[4], style: sample[5],
                                winkSide: sample[6], winkLid: sample[7], surprise: sample[8], vergence: sample[9] || 0 });
  if (stampMs >= samples[samples.length - 1][0]) return toPose(samples[samples.length - 1]);
  for (let sampleIndex = samples.length - 1; sampleIndex > 0; sampleIndex--) {
    const earlier = samples[sampleIndex - 1], later = samples[sampleIndex];
    if (stampMs >= earlier[0]) {
      const blend = later[0] > earlier[0] ? (stampMs - earlier[0]) / (later[0] - earlier[0]) : 0;
      const pose = toPose(earlier);
      [["gazeX", 1], ["gazeY", 2], ["lid", 3], ["pupil", 4], ["winkLid", 7], ["surprise", 8], ["vergence", 9]].forEach(([field, column]) => {
        pose[field] = Math.round((earlier[column] || 0) + ((later[column] || 0) - (earlier[column] || 0)) * blend);
      });
      return pose;
    }
  }
  return toPose(samples[0]);
}
let flagDrawnAtMs = 0;
function animateEyes() {
  requestAnimationFrame(animateEyes);
  if (panelState.activeMode === 4 && latestStatus) {
    const nowMs = performance.now();
    if (latestStatus.flagWave === false ? flagDrawnAtMs === 0 : nowMs - flagDrawnAtMs >= 33) {
      flagDrawnAtMs = nowMs;
      drawFlag(byId("liveCanvas"), nowMs, latestStatus.flagWave !== false);
    }
    return;
  }
  flagDrawnAtMs = 0;
  if (panelState.activeMode !== 1 || !liveState.targetPose) return;
  if (eyePreview.samples.length && eyePreview.clockOffsetMs !== null && liveState.targetPose.eyeSamples) {
    const pose = eyePreviewPose(performance.now() + eyePreview.clockOffsetMs - EYE_PREVIEW_DELAY_MS);
    pose.eyeColor = liveState.targetPose.eyeColor;
    drawEyes(byId("liveCanvas"), pose, liveState.targetPose.side);
    return;
  }
  const blendAmount = Math.min(1, (performance.now() - liveState.sampleTimeMs) / 100);
  const fromPose = liveState.previousPose, toPose = liveState.targetPose;
  drawEyes(byId("liveCanvas"), {
    gazeX: fromPose.gazeX + (toPose.gazeX - fromPose.gazeX) * blendAmount,
    gazeY: fromPose.gazeY + (toPose.gazeY - fromPose.gazeY) * blendAmount,
    lid: toPose.lid,
    pupil: toPose.pupil,
    eyeColor: toPose.eyeColor,
    style: toPose.style,
    winkSide: toPose.winkSide,
    winkLid: toPose.winkLid,
    surprise: toPose.surprise,
    vergence: (fromPose.vergence || 0) + ((toPose.vergence || 0) - (fromPose.vergence || 0)) * blendAmount
  }, toPose.side);
}
function boardBases() {
  const baseUrls = [""];
  if (panelState.side === 0 && panelState.peerIp) baseUrls.push("http://" + panelState.peerIp);
  return baseUrls;
}

async function deleteEverywhere(fields) {
  const results = await Promise.allSettled(boardBases().map((baseUrl) => postForm(baseUrl + "/api/delete", fields)));
  if (results[0].status === "rejected") throw results[0].reason;
}

function renderImageList(imageInfos, currentBase) {
  const listHolder = byId("imageList");
  listHolder.innerHTML = "";
  if (!imageInfos.length) {
    listHolder.innerHTML = '<div class="inactive-note">No images yet. Add one above.</div>';
    return;
  }
  imageInfos.forEach((imageInfo) => {
    const fileLabel = imageInfo.name.replace(/\.tti$/, "");
    const baseLabel = fileLabel.replace(/_(L|R)$/, "");
    const itemRow = document.createElement("div");
    itemRow.className = "image-item" + (baseLabel === currentBase ? " current" : "");
    const nameLabel = document.createElement("div");
    nameLabel.className = "name";
    nameLabel.textContent = fileLabel;
    const metaLabel = document.createElement("div");
    metaLabel.className = "meta";
    const sizeMatches = imageInfo.width === panelState.width && imageInfo.height === panelState.height;
    metaLabel.textContent = (sizeMatches ? "" : imageInfo.width + "×" + imageInfo.height + " (other panel) · ") +
      (imageInfo.frames > 1 ? imageInfo.frames + " frames · " : "") + formatBytes(imageInfo.bytes);
    if (!sizeMatches) itemRow.style.opacity = "0.55";
    const showButton = document.createElement("button");
    showButton.type = "button";
    showButton.className = "small";
    showButton.textContent = "Show";
    showButton.onclick = () => postForm("/api/show", { name: baseLabel }).then(refreshStatus).catch((requestError) => toast(requestError.message, true));
    const deleteButton = document.createElement("button");
    deleteButton.type = "button";
    deleteButton.className = "small danger";
    deleteButton.textContent = "Delete";
    deleteButton.onclick = () => {
      if (!confirm("Delete " + fileLabel + "?")) return;
      deleteEverywhere({ name: fileLabel })
        .then(() => { toast("Deleted " + fileLabel); refreshStatus(); })
        .catch((requestError) => toast(requestError.message, true));
    };
    showButton.disabled = !sizeMatches;
    itemRow.append(nameLabel, metaLabel, showButton, deleteButton);
    listHolder.append(itemRow);
  });
}

let renderedLogoKey = "";
function renderLogos(logoInfos) {
  const logoKey = logoInfos.map((logoInfo) => logoInfo.name + logoInfo.bytes).join(",");
  if (logoKey === renderedLogoKey) return;
  renderedLogoKey = logoKey;
  const logoHolder = byId("logoGrid");
  logoHolder.innerHTML = "";
  if (!logoInfos.length) { logoHolder.innerHTML = '<div class="inactive-note">No team logos yet.</div>'; return; }
  logoInfos.forEach((logoInfo) => {
    const teamCode = logoInfo.name.replace(/\.tti$/, "");
    const logoTile = document.createElement("div");
    logoTile.className = "logo-tile";
    const logoCanvas = document.createElement("canvas");
    const nameLine = document.createElement("div");
    nameLine.textContent = teamCode + (logoInfo.frames > 1 ? " (anim)" : "");
    const deleteButton = document.createElement("button");
    deleteButton.type = "button";
    deleteButton.className = "small danger";
    deleteButton.textContent = "Delete";
    deleteButton.onclick = () => {
      if (!confirm("Delete the " + teamCode + " logo?")) return;
      deleteEverywhere({ name: teamCode, kind: "logo" })
        .then(() => { toast("Deleted " + teamCode); refreshStatus(); })
        .catch((requestError) => toast(requestError.message, true));
    };
    logoTile.append(logoCanvas, nameLine, deleteButton);
    logoHolder.append(logoTile);
    fetch("/api/file?kind=logo&name=" + encodeURIComponent(teamCode))
      .then((response) => response.arrayBuffer())
      .then((fileBuffer) => {
        const parsedClip = parseTti(fileBuffer);
        if (parsedClip.frames.length) paintPixels(logoCanvas, parsedClip.frames[0].pixels, parsedClip.width, parsedClip.height);
      }).catch(() => {});
  });
}

// ------------------------------------------------------------------
//  Decode + convert (all frames when the browser has ImageDecoder)
// ------------------------------------------------------------------
async function decodeFile(imageFile) {
  const decodedFrames = [];
  if ("ImageDecoder" in window) {
    try {
      const imageDecoder = new ImageDecoder({ data: await imageFile.arrayBuffer(), type: imageFile.type });
      await imageDecoder.tracks.ready;
      const frameTotal = Math.min(imageDecoder.tracks.selectedTrack.frameCount, panelState.maxFrames);
      for (let frameNumber = 0; frameNumber < frameTotal; frameNumber++) {
        const decodeResult = await imageDecoder.decode({ frameIndex: frameNumber });
        const videoFrame = decodeResult.image;
        const frameBitmap = await createImageBitmap(videoFrame);
        const delayMs = videoFrame.duration ? Math.round(videoFrame.duration / 1000) : 100;
        videoFrame.close();
        decodedFrames.push({ bitmap: frameBitmap, delayMs: Math.max(20, delayMs || 100) });
      }
      imageDecoder.close();
      if (decodedFrames.length) return decodedFrames;
    } catch (decodeError) {
      console.warn("ImageDecoder failed, using first frame only", decodeError);
    }
  }
  return [{ bitmap: await createImageBitmap(imageFile), delayMs: 0 }];
}

const uploadKind = () => document.querySelector('input[name="uploadKind"]:checked').value;
const targetSize = () => uploadKind() === "logo"
  ? { width: panelState.logoSize, height: panelState.logoSize }
  : { width: panelState.width, height: panelState.height };

const workCanvas = document.createElement("canvas");
function renderFrame(frameBitmap) {
  const { width: targetWidth, height: targetHeight } = targetSize();
  workCanvas.width = targetWidth;
  workCanvas.height = targetHeight;
  const workContext = workCanvas.getContext("2d", { willReadFrequently: true });
  const fitMode = document.querySelector('input[name="fitMode"]:checked').value;
  workContext.fillStyle = "#000";
  workContext.fillRect(0, 0, targetWidth, targetHeight);
  workContext.imageSmoothingEnabled = true;
  workContext.imageSmoothingQuality = "high";
  let drawWidth = targetWidth, drawHeight = targetHeight;
  if (fitMode !== "stretch") {
    const widthScale = targetWidth / frameBitmap.width;
    const heightScale = targetHeight / frameBitmap.height;
    const chosenScale = fitMode === "cover" ? Math.max(widthScale, heightScale) : Math.min(widthScale, heightScale);
    drawWidth = frameBitmap.width * chosenScale;
    drawHeight = frameBitmap.height * chosenScale;
  }
  workContext.drawImage(frameBitmap, (targetWidth - drawWidth) / 2, (targetHeight - drawHeight) / 2, drawWidth, drawHeight);

  const rgbaBytes = workContext.getImageData(0, 0, targetWidth, targetHeight).data;
  const saturationFactor = 1 + Number(byId("saturationBoost").value) / 100;
  const pixels565 = new Uint16Array(targetWidth * targetHeight);
  for (let pixelNumber = 0; pixelNumber < pixels565.length; pixelNumber++) {
    const byteOffset = pixelNumber * 4;
    let redValue = rgbaBytes[byteOffset], greenValue = rgbaBytes[byteOffset + 1], blueValue = rgbaBytes[byteOffset + 2];
    if (saturationFactor !== 1) {
      const grayValue = 0.299 * redValue + 0.587 * greenValue + 0.114 * blueValue;
      redValue = Math.min(255, Math.max(0, grayValue + (redValue - grayValue) * saturationFactor));
      greenValue = Math.min(255, Math.max(0, grayValue + (greenValue - grayValue) * saturationFactor));
      blueValue = Math.min(255, Math.max(0, grayValue + (blueValue - grayValue) * saturationFactor));
    }
    pixels565[pixelNumber] = ((redValue & 0xF8) << 8) | ((greenValue & 0xFC) << 3) | (blueValue >> 3);
  }
  return pixels565;
}

function convertAllFrames() {
  if (!sourceFrames.length) return;
  const { width: targetWidth, height: targetHeight } = targetSize();
  convertedFrames = sourceFrames.map((sourceFrame) => ({ pixels: renderFrame(sourceFrame.bitmap), delayMs: sourceFrame.delayMs }));
  const totalBytes = 12 + convertedFrames.length * (4 + targetWidth * targetHeight * 2);
  byId("frameInfo").textContent = targetWidth + "×" + targetHeight + " · " +
    (convertedFrames.length > 1 ? convertedFrames.length + " frames · " : "still · ") + formatBytes(totalBytes);
  byId("previewCanvas").classList.toggle("square", uploadKind() === "logo");
  if (uploadKind() !== "logo") byId("previewCanvas").style.aspectRatio = targetWidth + " / " + targetHeight;
  else byId("previewCanvas").style.aspectRatio = "";
  playFrames(byId("previewCanvas"), convertedFrames, targetWidth, targetHeight, previewTimerSlot);
}

function buildTtiFile() {
  const { width: targetWidth, height: targetHeight } = targetSize();
  const pixelCount = targetWidth * targetHeight;
  const frameStride = 4 + pixelCount * 2;
  const fileBuffer = new ArrayBuffer(12 + convertedFrames.length * frameStride);
  const fileView = new DataView(fileBuffer);
  "TTI1".split("").forEach((magicChar, charIndex) => fileView.setUint8(charIndex, magicChar.charCodeAt(0)));
  fileView.setUint16(4, targetWidth, true);
  fileView.setUint16(6, targetHeight, true);
  fileView.setUint16(8, convertedFrames.length, true);
  fileView.setUint16(10, 0, true);
  convertedFrames.forEach((frameData, frameNumber) => {
    const framePos = 12 + frameNumber * frameStride;
    fileView.setUint16(framePos, Math.min(65535, frameData.delayMs), true);
    fileView.setUint16(framePos + 2, 0, true);
    for (let pixelNumber = 0; pixelNumber < pixelCount; pixelNumber++) {
      fileView.setUint16(framePos + 4 + pixelNumber * 2, frameData.pixels[pixelNumber], true);
    }
  });
  return new Blob([fileBuffer], { type: "application/octet-stream" });
}

function updateKindHints() {
  const chosenKind = uploadKind();
  const hintTexts = {
    both: "Same picture on both panels.",
    L: "Saved as name_L: shows on the Left panel; pair it with a Right image of the same name.",
    R: "Saved as name_R: shows on the Right panel; pair it with a Left image of the same name.",
    logo: panelState.logoSize + " × " + panelState.logoSize + " team logo for Game mode. Name it with the team code, e.g. KC."
  };
  byId("kindHint").textContent = hintTexts[chosenKind];
  byId("nameLabel").textContent = chosenKind === "logo" ? "Team code" : "Name";
  byId("nameHint").textContent = chosenKind === "logo" ? "Same code Q-SYS sends (KC, BUF, PHI …)." : "Letters, numbers, - and _ . Same name replaces the old one.";
  byId("imageNameInput").maxLength = chosenKind === "logo" ? 5 : 22;
  convertAllFrames();
}

async function loadChosenFile(imageFile) {
  if (!imageFile) return;
  byId("uploadStatus").textContent = "Decoding…";
  byId("convertBox").style.display = "block";
  try {
    sourceFrames.forEach((sourceFrame) => sourceFrame.bitmap.close && sourceFrame.bitmap.close());
    sourceFrames = await decodeFile(imageFile);
    const suggestedName = imageFile.name.replace(/\.[^.]+$/, "").replace(/[^A-Za-z0-9_-]+/g, "_");
    byId("imageNameInput").value = uploadKind() === "logo" ? suggestedName.toUpperCase().slice(0, 5) : suggestedName.slice(0, 22);
    convertAllFrames();
    byId("uploadStatus").textContent = "";
  } catch (loadError) {
    byId("uploadStatus").textContent = "Could not read that image: " + loadError.message;
  }
}

function uploadToBoard(baseUrl, query, fileBlob, fileName, reportProgress) {
  return new Promise((resolve, reject) => {
    const uploadForm = new FormData();
    uploadForm.append("file", fileBlob, fileName);
    const uploadRequest = new XMLHttpRequest();
    uploadRequest.open("POST", baseUrl + "/api/upload?" + query);
    if (reportProgress) {
      uploadRequest.upload.onprogress = (progressEvent) => {
        if (!progressEvent.lengthComputable) return;
        reportProgress(progressEvent.loaded / progressEvent.total);
      };
    }
    uploadRequest.onload = () => {
      let reply = {};
      try { reply = JSON.parse(uploadRequest.responseText); } catch (parseError) { /* handled below */ }
      if (reply.ok) resolve(reply); else reject(new Error(reply.error || ("HTTP " + uploadRequest.status)));
    };
    uploadRequest.onerror = () => reject(new Error("connection failed"));
    uploadRequest.send(uploadForm);
  });
}

async function uploadCurrent() {
  if (!convertedFrames.length) return;
  const chosenKind = uploadKind();
  let cleanName = (byId("imageNameInput").value || "image").replace(/[^A-Za-z0-9_-]+/g, "_");
  if (chosenKind === "logo") cleanName = cleanName.replace(/[^A-Za-z0-9]/g, "").toUpperCase().slice(0, 5);
  else cleanName = cleanName.replace(/_(L|R)$/, "").slice(0, 22) + (chosenKind === "both" ? "" : "_" + chosenKind);
  if (!cleanName) { toast("Enter a name", true); return; }
  const query = "name=" + encodeURIComponent(cleanName) + (chosenKind === "logo" ? "&kind=logo" : "");
  const fileBlob = buildTtiFile();
  const boardUrls = boardBases();

  byId("uploadButton").disabled = true;
  byId("uploadProgress").style.display = "block";
  byId("uploadProgressFill").style.width = "0";
  const progressByBoard = boardUrls.map(() => 0);
  const showProgress = () => {
    const percentDone = Math.round(100 * progressByBoard.reduce((sum, value) => sum + value, 0) / boardUrls.length);
    byId("uploadProgressFill").style.width = percentDone + "%";
    byId("uploadStatus").textContent = "Uploading " + percentDone + "%" + (boardUrls.length > 1 ? " (both panels)" : "");
  };
  const results = await Promise.allSettled(boardUrls.map((baseUrl, boardIndex) =>
    uploadToBoard(baseUrl, query, fileBlob, cleanName + ".tti", (fraction) => { progressByBoard[boardIndex] = fraction; showProgress(); })));
  byId("uploadButton").disabled = false;
  byId("uploadStatus").textContent = "";
  setTimeout(() => byId("uploadProgress").style.display = "none", 800);

  const failedBoards = results.map((result, boardIndex) => result.status === "rejected" ? (boardIndex === 0 ? "this panel" : "Right panel") + ": " + result.reason.message : null).filter(Boolean);
  if (failedBoards.length) toast("Upload failed - " + failedBoards.join("; "), true);
  else toast((chosenKind === "logo" ? "Logo " : "Uploaded ") + cleanName + (boardUrls.length > 1 ? " to both panels" : ""));
  liveLoadedKey = null;
  renderedLogoKey = "";
  refreshStatus();
}


// ------------------------------------------------------------------
//  Teams from ESPN: the board downloads the team list (ESPN's API can't be
//  read from a web page), the page downloads each logo from ESPN's image
//  server (which allows it), shrinks it and saves it on both panels.
// ------------------------------------------------------------------
function logoToTti(logoBitmap, logoSize) {
  const workCanvas = document.createElement("canvas");
  workCanvas.width = logoSize;
  workCanvas.height = logoSize;
  const workContext = workCanvas.getContext("2d");
  workContext.fillStyle = "#000";
  workContext.fillRect(0, 0, logoSize, logoSize);
  workContext.imageSmoothingEnabled = true;
  workContext.imageSmoothingQuality = "high";
  workContext.drawImage(logoBitmap, 0, 0, logoSize, logoSize);
  const rgbaBytes = workContext.getImageData(0, 0, logoSize, logoSize).data;
  const fileBuffer = new ArrayBuffer(12 + 4 + logoSize * logoSize * 2);
  const fileView = new DataView(fileBuffer);
  "TTI1".split("").forEach((magicChar, charIndex) => fileView.setUint8(charIndex, magicChar.charCodeAt(0)));
  fileView.setUint16(4, logoSize, true);
  fileView.setUint16(6, logoSize, true);
  fileView.setUint16(8, 1, true);       // one frame
  fileView.setUint16(10, 0, true);
  fileView.setUint16(12, 0, true);      // frame delay
  fileView.setUint16(14, 0, true);
  for (let pixelNumber = 0; pixelNumber < logoSize * logoSize; pixelNumber++) {
    const byteOffset = pixelNumber * 4;
    const color565 = ((rgbaBytes[byteOffset] & 0xF8) << 8) | ((rgbaBytes[byteOffset + 1] & 0xFC) << 3) | (rgbaBytes[byteOffset + 2] >> 3);
    fileView.setUint16(16 + pixelNumber * 2, color565, true);
  }
  return new Blob([fileBuffer], { type: "application/octet-stream" });
}

async function refreshTeamsFromEspn() {
  const refreshButton = byId("espnRefreshButton");
  const statusLine = byId("espnStatus");
  refreshButton.disabled = true;
  try {
    statusLine.textContent = "Getting the team list from ESPN…";
    await api("/api/teams/refresh", { method: "POST" }, 30000);
    const teamList = await api("/api/teams", null, 10000);
    const logoSize = panelState.logoSize;
    const logoStyle = byId("espnLogoStyle").value;
    const downloadSize = Math.min(500, Math.max(64, logoSize * 4));
    const boardUrls = boardBases();
    const failedTeams = [];
    for (let teamIndex = 0; teamIndex < teamList.teams.length; teamIndex++) {
      const teamInfo = teamList.teams[teamIndex];
      statusLine.textContent = "Logo " + (teamIndex + 1) + " of " + teamList.teams.length + ": " + teamInfo.name +
        (boardUrls.length > 1 ? " (both panels)" : "");
      try {
        const logoPath = "/i/teamlogos/nfl/" + logoStyle + "/" + teamInfo.code.toLowerCase() + ".png";
        const logoUrl = "https://a.espncdn.com/combiner/i?img=" + encodeURIComponent(logoPath) + "&w=" + downloadSize + "&h=" + downloadSize;
        const logoResponse = await fetch(logoUrl, { mode: "cors" });
        if (!logoResponse.ok) throw new Error("HTTP " + logoResponse.status);
        const logoBitmap = await createImageBitmap(await logoResponse.blob());
        const logoFile = logoToTti(logoBitmap, logoSize);
        logoBitmap.close && logoBitmap.close();
        const query = "name=" + encodeURIComponent(teamInfo.code) + "&kind=logo";
        for (const baseUrl of boardUrls) await uploadToBoard(baseUrl, query, logoFile, teamInfo.code + ".tti");
      } catch (logoError) {
        failedTeams.push(teamInfo.code + " (" + logoError.message + ")");
      }
    }
    Object.keys(logoCache).forEach((teamCode) => delete logoCache[teamCode]);
    renderedLogoKey = "";
    liveLoadedKey = null;
    statusLine.textContent = teamList.count + " teams and " + (teamList.teams.length - failedTeams.length) + " logos updated" +
      (failedTeams.length ? ". No logo for: " + failedTeams.join(", ") : "") + ".";
    toast("Teams and logos updated from ESPN", failedTeams.length > 0);
  } catch (refreshError) {
    statusLine.textContent = "ESPN refresh failed: " + refreshError.message;
    toast("ESPN refresh failed: " + refreshError.message, true);
  } finally {
    refreshButton.disabled = false;
    refreshStatus();
  }
}

// ------------------------------------------------------------------
//  Status (polled; also follows changes made elsewhere)
// ------------------------------------------------------------------
function setConnection(isOnline) {
  byId("brandDot").className = "brand-dot " + (isOnline ? "online" : "offline");
  byId("connection").className = "connection " + (isOnline ? "online" : "offline");
  byId("connection").textContent = isOnline ? "online" : "offline";
}
let statusBusy = false;
async function pollStatus() {
  if (statusBusy) return;
  statusBusy = true;
  try {
    const status = await api("/api/status", null, STATUS_TIMEOUT_MS);
    lastStatusOkMs = Date.now();
    setConnection(true);
    if (waitingForReboot) { location.reload(); return; }
    latestStatus = status;
    renderStatus(status);
    // Settings changed elsewhere (BOOT button, Q-SYS, another browser): reload them
    if (knownRevision !== null && status.settingsRevision !== knownRevision && savedSettings) {
      if (changedKeys().length === 0) await loadSettings();
      else toast("Settings were changed elsewhere — Discard to see them");
    }
    knownRevision = status.settingsRevision;
  } catch (statusError) {
    if (!lastStatusOkMs || Date.now() - lastStatusOkMs > OFFLINE_AFTER_MS) setConnection(false);
  } finally {
    statusBusy = false;
  }
}
function fitTileValues() {
  document.querySelectorAll(".tile .value").forEach(valueElement => {
    valueElement.style.fontSize = "";
    let fontSize = 20;
    while (valueElement.scrollWidth > valueElement.clientWidth && fontSize > 13) {
      fontSize -= 1;
      valueElement.style.fontSize = fontSize + "px";
    }
  });
}
window.addEventListener("resize", fitTileValues);

// Share of the stream's packets that never arrived, from the RTP sequence numbers
function lossPercent(status) {
  const expectedPackets = status.audioPackets + status.audioLostPerSecond;
  return expectedPackets ? Math.round(status.audioLostPerSecond * 100 / expectedPackets) : 0;
}

// Follow people: the radar's state in words
function renderRadarStatus(status) {
  const statusText = byId("radarStatusText");
  if (!statusText) return;
  if (status.side !== 0) { statusText.textContent = "The radar goes on the Left board; this Right panel follows the Left panel's eyes."; return; }
  if (!status.radarConnected) {
    statusText.textContent = "No radar data" + (status.radarFrames ? " for 2 s (it was sending - check the wiring)" : " - check the radar's TX is on IO46, its GND on the header's GND and it has 5 V (not 3V3)") + ".";
    return;
  }
  const peopleText = status.radarPeople === 0 ? "No one seen" : status.radarPeople + (status.radarPeople === 1 ? " person" : " people") + " seen";
  let followText = "";
  if (status.radarFollowing) {
    const sideMeters = Math.abs(status.radarFollowX) / 1000, awayMeters = status.radarFollowY / 1000;
    followText = " · following someone " + awayMeters.toFixed(1) + " m out, " +
      (sideMeters < 0.15 ? "straight ahead" : sideMeters.toFixed(1) + " m to the " + (status.radarFollowX > 0 ? "right" : "left"));
  } else if (!status.followPeople) {
    followText = " · Follow people is off";
  }
  statusText.textContent = "Radar connected · " + peopleText + followText;
}

// Radar area: the room from above as the LD2450 sees it - its 120 degree, 6 m fan with
// a ring every metre and a line every 30 degrees, each person as a numbered dot in
// their own colour with a short trail, the followed person ringed
const RADAR_VIEW_RANGE_MM = 6000;
const RADAR_PERSON_COLORS = ["#3ddc84", "#ffb020", "#2c8cff"];
const radarTrails = [[], [], []];
function drawRoom(liveData) {
  const roomCanvas = byId("roomCanvas");
  if (!roomCanvas || roomCanvas.offsetParent === null) return;
  const pixelRatio = window.devicePixelRatio || 1;
  const cssWidth = roomCanvas.clientWidth || 640, cssHeight = cssWidth * 330 / 640;
  if (roomCanvas.width !== Math.round(cssWidth * pixelRatio)) {
    roomCanvas.width = Math.round(cssWidth * pixelRatio);
    roomCanvas.height = Math.round(cssHeight * pixelRatio);
  }
  const drawContext = roomCanvas.getContext("2d");
  drawContext.setTransform(pixelRatio, 0, 0, pixelRatio, 0, 0);
  drawContext.clearRect(0, 0, cssWidth, cssHeight);
  const themeColor = (name, fallback) => getComputedStyle(document.body).getPropertyValue(name).trim() || fallback;
  const textColor = themeColor("--text", "#e8e6e1"), mutedColor = themeColor("--muted", "#8b8f98");
  const lineColor = themeColor("--line", "#2a2e35"), accentColor = themeColor("--accent", "#ffb020");

  const originX = cssWidth / 2, originY = 26;
  const scale = (cssHeight - originY - 22) / RADAR_VIEW_RANGE_MM;
  const toCanvas = (point) => [originX + point[0] * scale, originY + point[1] * scale];
  const fanStart = Math.PI / 2 - Math.PI / 3, fanEnd = Math.PI / 2 + Math.PI / 3;

  // the fan the radar sees
  drawContext.fillStyle = accentColor;
  drawContext.globalAlpha = 0.07;
  drawContext.beginPath();
  drawContext.moveTo(originX, originY);
  drawContext.arc(originX, originY, RADAR_VIEW_RANGE_MM * scale, fanStart, fanEnd);
  drawContext.closePath();
  drawContext.fill();
  drawContext.globalAlpha = 1;
  // a ring every metre, labelled down the middle
  drawContext.font = "10px sans-serif";
  drawContext.lineWidth = 1;
  for (let meters = 1; meters <= 6; meters++) {
    const radius = meters * 1000 * scale;
    drawContext.strokeStyle = meters === 6 ? mutedColor : lineColor;
    drawContext.setLineDash(meters === 6 ? [] : [3, 4]);
    drawContext.beginPath();
    drawContext.arc(originX, originY, radius, fanStart, fanEnd);
    drawContext.stroke();
    drawContext.fillStyle = mutedColor;
    drawContext.fillText(meters + " m", originX + 4, originY + radius - 3);
  }
  drawContext.setLineDash([]);
  // a line every 30 degrees
  [-60, -30, 0, 30, 60].forEach((degrees) => {
    const angle = Math.PI / 2 - degrees * Math.PI / 180;
    const edgeX = originX + Math.cos(angle) * RADAR_VIEW_RANGE_MM * scale, edgeY = originY + Math.sin(angle) * RADAR_VIEW_RANGE_MM * scale;
    drawContext.strokeStyle = degrees === 0 ? mutedColor : lineColor;
    drawContext.beginPath();
    drawContext.moveTo(originX, originY);
    drawContext.lineTo(edgeX, edgeY);
    drawContext.stroke();
    if (degrees !== 0) {
      // just outside the 6 m ring, at the end of the line
      drawContext.fillStyle = mutedColor;
      drawContext.textAlign = "center";
      const labelRadius = RADAR_VIEW_RANGE_MM * scale + 12;
      drawContext.fillText(Math.abs(degrees) + "°", originX + Math.cos(angle) * labelRadius, originY + Math.sin(angle) * labelRadius + 3);
      drawContext.textAlign = "left";
    }
  });
  // the panels (as seen facing them: Left on the left) and the radar between them
  drawContext.fillStyle = mutedColor;
  drawContext.fillRect(originX - 74, 6, 50, 6);
  drawContext.fillRect(originX + 24, 6, 50, 6);
  drawContext.textAlign = "center";
  drawContext.fillText("Left", originX - 49, 23);
  drawContext.fillText("Right", originX + 49, 23);
  drawContext.textAlign = "left";
  drawContext.fillStyle = accentColor;
  drawContext.fillRect(originX - 5, 4, 10, 8);

  // people: trails, dots, numbers; the followed one ringed
  const people = liveData && Array.isArray(liveData.people) ? liveData.people : [];
  for (let personIndex = 0; personIndex < 3; personIndex++) {
    const trail = radarTrails[personIndex];
    if (people[personIndex]) trail.push([people[personIndex][0], people[personIndex][1]]);
    else trail.length = 0;
    if (trail.length > 24) trail.splice(0, trail.length - 24);
  }
  people.forEach((person, personIndex) => {
    const personColor = RADAR_PERSON_COLORS[personIndex] || textColor;
    const trail = radarTrails[personIndex];
    drawContext.strokeStyle = personColor;
    drawContext.globalAlpha = 0.45;
    drawContext.lineWidth = 2;
    drawContext.beginPath();
    trail.forEach((trailPoint, trailIndex) => {
      const [trailX, trailY] = toCanvas(trailPoint);
      if (trailIndex === 0) drawContext.moveTo(trailX, trailY); else drawContext.lineTo(trailX, trailY);
    });
    drawContext.stroke();
    drawContext.globalAlpha = 1;
    drawContext.lineWidth = 1;
    const [dotX, dotY] = toCanvas(person);
    drawContext.fillStyle = personColor;
    drawContext.beginPath();
    drawContext.arc(dotX, dotY, 7, 0, Math.PI * 2);
    drawContext.fill();
    drawContext.fillStyle = "#0d0e10";
    drawContext.font = "bold 10px sans-serif";
    drawContext.textAlign = "center";
    drawContext.fillText(String(personIndex + 1), dotX, dotY + 3.5);
    drawContext.textAlign = "left";
    drawContext.font = "10px sans-serif";
  });
  if (liveData && Array.isArray(liveData.follow)) {
    const [ringX, ringY] = toCanvas(liveData.follow);
    drawContext.strokeStyle = textColor;
    drawContext.lineWidth = 2;
    drawContext.beginPath();
    drawContext.arc(ringX, ringY, 12, 0, Math.PI * 2);
    drawContext.stroke();
    drawContext.lineWidth = 1;
  }
  if (!people.length) {
    drawContext.fillStyle = mutedColor;
    drawContext.textAlign = "center";
    drawContext.fillText(liveData && liveData.people ? "No one seen" : "No radar data", originX, originY + RADAR_VIEW_RANGE_MM * scale * 0.55);
    drawContext.textAlign = "left";
  }

  // each person in words: where they are and how fast they're moving
  const peopleList = byId("radarPeopleList");
  if (peopleList) {
    peopleList.innerHTML = people.map((person, personIndex) => {
      const sideMeters = Math.abs(person[0]) / 1000;
      const sideText = sideMeters < 0.15 ? "straight ahead" : sideMeters.toFixed(1) + " m " + (person[0] > 0 ? "right" : "left");
      const speedText = person.length > 2 && Math.abs(person[2]) >= 10 ? " · " + (Math.abs(person[2]) / 100).toFixed(1) + " m/s" : "";
      const followed = liveData.follow && Math.hypot(liveData.follow[0] - person[0], liveData.follow[1] - person[1]) < 400 ? " · followed" : "";
      return "<span><span class='person-dot' style='background:" + RADAR_PERSON_COLORS[personIndex] + "'></span>" +
             (personIndex + 1) + ": " + (person[1] / 1000).toFixed(1) + " m out, " + sideText + speedText + followed + "</span>";
    }).join("");
  }
}

function renderStatus(status) {
  Object.assign(panelState, {
    width: status.width, height: status.height, logoSize: status.logoSize, maxFrames: status.maxFrames,
    side: status.side, peerIp: status.peerIp, following: status.following, mode: status.mode, activeMode: status.activeMode
  });
  const isLeft = status.side === 0;
  const sideName = isLeft ? "Left" : "Right";
  document.body.classList.toggle("follower", !isLeft);
  byId("nodeSubtitle").textContent = status.hostname + ".local";
  byId("sideLevel").innerHTML = "<span class='login-prefix'>Panel: </span><b>" + sideName + "</b>";
  document.title = "BD Eyes " + sideName;

  byId("setupBanner").classList.toggle("visible", status.setupMode);
  // Right panel: only a problem is worth a banner (following the Left panel is normal)
  byId("followerBanner").classList.toggle("visible", !isLeft && !status.following && !status.setupMode);
  byId("followerBannerText").textContent = "The Left panel isn't on the network right now, so this Right panel is running on its own.";
  byId("leaderLink").style.display = "none";
  byId("noFollowerBanner").classList.toggle("visible", isLeft && !status.peerOnline && !status.setupMode && !status.otherLeftIp);
  // Two boards set to Left: only one can lead
  byId("otherLeftBanner").classList.toggle("visible", !!status.otherLeftIp);
  byId("otherLeftBannerText").textContent = !status.otherLeftIp ? "" : isLeft
    ? "Another board set to Left is on the network at " + status.otherLeftIp + ". Only one board can be Left: set that one to Right under Network, or turn it off."
    : "Two boards set to Left are on the network. This Right panel follows " + status.peerIp + " and ignores " + status.otherLeftIp +
      ". Set the extra board to Right under Network, or turn it off.";

  renderRadarStatus(status);

  // Live output
  const modeName = MODE_NAMES[status.activeMode] || "—";
  byId("modePill").textContent = modeName;
  byId("liveName").textContent = sideName + " panel";
  byId("liveSize").textContent = status.panelModelName + " · " + status.width + " × " + status.height + " · 1/" + status.activeScan;
  byId("liveCanvas").style.aspectRatio = status.width + " / " + status.height;
  byId("liveCanvas").style.maxWidth = status.width === status.height ? "320px" : "576px";
  byId("liveCanvas").nextElementSibling.style.maxWidth = byId("liveCanvas").style.maxWidth;

  byId("inputValue").textContent = modeName;
  byId("inputSub").textContent = (status.following ? "Following Left" : status.manualLook >= 0 ? "By hand" : status.prioritySlot ? "Priority " + status.prioritySlot : "Last in list") + " · " +
    (status.activeMode === 0 ? (status.currentImage || "no images")
    : status.activeMode === 3 ? (status.game.away && status.game.home ? status.game.away + " @ " + status.game.home : "waiting for Q-SYS")
    : status.activeMode === 2 ? status.aesGroup + ":" + status.aesPort : "blink + look");

  if (status.network === "Ethernet") {
    byId("networkLabel").textContent = "Network";
    byId("networkValue").textContent = status.ip;
    byId("networkSub").textContent = (status.linkSpeed || "—") + " Mb/s · " + (status.staticInUse ? "static" : "DHCP") + " · " + status.mac;
  } else if (status.setupMode) {
    byId("networkLabel").textContent = "Network";
    byId("networkValue").textContent = "Setup AP";
    byId("networkSub").textContent = status.apName + " · " + status.ip;
  } else {
    byId("networkLabel").textContent = "WiFi";
    byId("networkValue").textContent = status.ip;
    byId("networkSub").textContent = status.rssi + " dBm · " + status.ssid + " · " + (status.staticInUse ? "static" : "DHCP");
  }

  byId("peerValue").textContent = status.peerOnline ? "Online" : "Not seen";
  byId("peerValue").className = "value " + (status.peerOnline ? "good" : "warn");
  byId("peerSub").textContent = (isLeft ? "Right " : "Left ") + (status.peerIp || "—");

  const audioLive = status.audioPackets > 0 && status.audioChannels > 0 && status.audioFormatKnown !== false;
  // the receiver runs whenever the RTA is in the Content list (or on screen), not only while it shows
  const audioWanted = status.audioListening !== undefined ? status.audioListening : status.mode === 2;
  byId("audioValue").textContent = audioLive ? status.audioPeakDb + " dB" : (audioWanted ? "No stream" : "Off");
  byId("audioValue").className = "value " + (audioLive ? "good" : audioWanted ? "bad" : "idle");
  byId("audioSub").textContent = audioLive
    ? status.audioPackets + " pkt/s · " + status.audioChannels + " ch" + (status.audioLostPerSecond ? " · " + lossPercent(status) + "% lost" : "") +
      (status.audioOtherPackets ? " · other streams ignored" : "")
    : (audioWanted && status.audioPackets > 0 ? "reading the stream format…"
       : audioWanted && status.audioDatagrams > 0 ? status.audioDatagrams + " pkt/s, not RTP audio" : "AES67");
  byId("spectrumLevel").textContent = audioLive ? "Peak " + status.audioPeakDb + " dBFS on this panel's channel" : "No audio";
  // Levels from a Q-SYS RTA (the BD Eyes plugin's RTA page) take over while they arrive
  if (status.rtaFromQsys) {
    byId("audioValue").textContent = "Q-SYS RTA";
    byId("audioValue").className = "value good";
    byId("audioSub").textContent = status.rtaStereo ? "stereo · this panel's side" : "same levels on both panels";
    byId("spectrumLevel").textContent = "Levels from the Q-SYS RTA";
  }
  // WiFi carries multicast at a low rate: lots of loss is the network, not the board
  const heavyLossHint = audioWanted && status.audioPackets > 0 && lossPercent(status) >= 20
    ? " · Heavy loss: WiFi struggles with multicast audio. A unicast stream to this board, or a longer packet time on the sender (fewer packets per second), loses far less." : "";
  byId("audioStreamStatus").textContent = status.rtaFromQsys
    ? "Levels from the Q-SYS RTA (" + (status.rtaStereo ? "stereo" : "same on both panels") + "): the BD Eyes plugin sends them, so the network stream below isn't used while they arrive"
    : (!audioWanted
      ? (status.following ? "Not listening: the Left panel's Content list doesn't use the RTA Spectrum"
                          : "Not listening: the RTA Spectrum isn't in the Content list")
    : audioLive ? "Stream " + status.audioStream + " · " + status.audioChannels + " ch L" + status.audioBits + " · " +
                  (status.audioSampleRate / 1000).toFixed(1) + " kHz · " +
                  status.audioSamplesPerPacket + " samples/packet (" + (status.audioSamplesPerPacket * 1000 / (status.audioSampleRate || 48000)).toFixed(2) + " ms) · " +
                  status.audioPackets + " packets/s, " + status.audioLostPerSecond + " lost/s (" + lossPercent(status) + "%) · payload " +
                  status.audioPayloadBytes + " bytes, type " + status.audioPayloadType + " · peak " + status.audioPeakDb + " dBFS" +
                  (status.audioOtherPackets ? " · " + status.audioOtherPackets + " packets from other streams ignored" : "")
    : status.audioPackets > 0 ? "Packets arriving (" + status.audioPackets + "/s, " + status.audioLostPerSecond + " lost/s, payload " +
                                status.audioPayloadBytes + " bytes, type " + status.audioPayloadType + "), working out the format… · timestamp step " + status.audioTimestampStep +
                                " per " + status.audioSequenceStep + " packet(s), " + status.audioLatePackets + " late/duplicate · socket: " + status.audioSocket
    : status.audioDatagrams > 0 ? status.audioDatagrams + " packets/s arriving on port " + status.aesPort + ", but none are RTP audio · socket: " + status.audioSocket
    : "Nothing received on " + status.aesGroup + ":" + status.aesPort + " · socket: " + (status.audioSocket || "?")) + heavyLossHint;

  const usedFraction = status.usedBytes / Math.max(1, status.totalBytes);
  byId("storageValue").textContent = Math.round(usedFraction * 100) + "%";
  byId("storageSub").textContent = formatBytes(status.usedBytes) + " of " + formatBytes(status.totalBytes);
  byId("storageFill").style.width = (usedFraction * 100).toFixed(1) + "%";
  byId("storageFill").className = usedFraction > .9 ? "bad" : usedFraction > .75 ? "warn" : "";
  // Power (est.): watts against this board's own supply, with the 2-second peak as a tick
  if (typeof status.watts === "number") {
    const supplyWatts = status.supplyWatts || 15;
    const powerPercent = status.watts / supplyWatts * 100;
    const powerLevel = powerPercent > 100 ? "bad" : powerPercent >= 85 ? "warn" : "good";
    byId("powerValue").textContent = status.watts.toFixed(1) + " W";
    byId("powerValue").className = "value " + (powerLevel === "good" ? "" : powerLevel);
    byId("powerSub").textContent = Math.round(powerPercent) + "% of " + supplyWatts.toFixed(1) + " W supply\npeak " + (status.peakWatts || status.watts).toFixed(1) + " W";
    byId("powerFill").style.width = Math.min(100, powerPercent) + "%";
    byId("powerFill").className = "power-fill " + (powerLevel === "good" ? "" : powerLevel);
    byId("powerPeak").style.left = "calc(" + Math.min(100, (status.peakWatts || status.watts) / supplyWatts * 100) + "% - 2px)";
  }
  byId("uptimeValue").textContent = formatUptime(status.uptimeSeconds);
  byId("uptimeSub").textContent = "v" + status.version + " · heap " + formatBytes(status.freeHeap);

  // Network card read-outs
  byId("wifiStatus").textContent = status.network === "WiFi" ? "Connected to " + status.ssid + " (" + status.rssi + " dBm)"
    : status.network === "Ethernet" ? (status.ssid ? "Standby: joins " + status.ssid + " if the Ethernet cable is unplugged" : "Off while on Ethernet (no network saved)")
    : status.setupMode && status.wifiJoining ? "Joining " + status.ssid + "…"
    : status.setupMode && status.wifiProblem ? "Could not join " + status.ssid + ": " + status.wifiProblem + ". Trying again every minute."
    : status.setupMode ? "Setup access point " + status.apName + " is on" : "Connecting…";
  byId("macDisplay").textContent = (status.hasEthernet ? "Ethernet / WiFi: " : "WiFi: ") + status.mac;

  // Input card read-outs
  const gameInfo = status.game;
  const possessionNames = ["", "Away", "Home"];
  byId("gameReadout").textContent = gameInfo.away || gameInfo.home
    ? "Home " + gameInfo.home + (gameInfo.homeRecord ? " (" + gameInfo.homeRecord + ")" : "") +
      "   Away " + gameInfo.away + (gameInfo.awayRecord ? " (" + gameInfo.awayRecord + ")" : "") +
      "   " + (GAME_STATUS_NAMES[gameInfo.phase] || "") +
      (gameInfo.possession ? "   Possession " + possessionNames[gameInfo.possession] : "") +
      (gameInfo.statusText ? "   \u201C" + gameInfo.statusText + "\u201D" : "")
    : "No game data yet";
  byId("gameUrlExample").textContent = "http://" + status.ip + "/api/game?home=KC&homeName=Kansas%20City%20Chiefs&homeRecord=9-3" +
    "&away=LAR&awayName=Los%20Angeles%20Rams&awayRecord=7-5&possession=home&status=live&statusText=Q2%208:42";
  byId("teamListReadout").textContent = status.teamCount ? status.teamCount + " teams saved" : "Not downloaded yet";
  byId("logoSizeLabel").textContent = "Team logos (" + status.logoSize + " × " + status.logoSize + " on this panel)";

  renderImageList(status.images, status.currentImage);
  renderLogos(status.logos);
  loadLivePreview(status);
  refreshDerived();
  fitTileValues();
}

// ------------------------------------------------------------------
//  Theme (same as DMXinator)
// ------------------------------------------------------------------
const THEME_STORAGE_KEY = "bdeyes.theme";
const lightSchemeQuery = window.matchMedia ? window.matchMedia("(prefers-color-scheme: light)") : null;
function storedThemeChoice() {
  try { return localStorage.getItem(THEME_STORAGE_KEY) || "auto"; } catch (error) { return "auto"; }
}
function applyTheme(themeChoice) {
  const lightWanted = themeChoice === "light" || (themeChoice === "auto" && lightSchemeQuery && lightSchemeQuery.matches);
  document.documentElement.dataset.theme = lightWanted ? "light" : "dark";
  document.querySelectorAll("#themeSwitch button").forEach((themeButton) =>
    themeButton.classList.toggle("active", themeButton.dataset.themeChoice === themeChoice));
}
document.querySelectorAll("#themeSwitch button").forEach((themeButton) => themeButton.addEventListener("click", () => {
  try { localStorage.setItem(THEME_STORAGE_KEY, themeButton.dataset.themeChoice); } catch (error) { /* not kept: fine */ }
  applyTheme(themeButton.dataset.themeChoice);
}));
if (lightSchemeQuery) lightSchemeQuery.addEventListener("change", () => applyTheme(storedThemeChoice()));
applyTheme(storedThemeChoice());

// ---- Collapsible cards: folded by default, one open at a time; the open one is remembered in this browser ----
const EXPANDED_STORAGE_KEY = "bdeyes.expandedCards";
function storedExpandedCards() {
  try { return JSON.parse(localStorage.getItem(EXPANDED_STORAGE_KEY) || "[]"); } catch (error) { return []; }
}
// Only one card open at a time: opening one folds the others.
function openOnlyCard(targetCard) {
  document.querySelectorAll(".card").forEach((card) => setCardCollapsed(card, card !== targetCard));
}
function toggleCard(card) {
  if (card.classList.contains("collapsed")) openOnlyCard(card);
  else setCardCollapsed(card, true);
}
function setCardCollapsed(card, collapsed) {
  if (!card || !card.id) return;
  card.classList.toggle("collapsed", collapsed);
  card.querySelector(":scope > header").setAttribute("aria-expanded", String(!collapsed));
  const expandedIds = storedExpandedCards().filter((cardId) => cardId !== card.id);
  if (!collapsed) expandedIds.push(card.id);
  try { localStorage.setItem(EXPANDED_STORAGE_KEY, JSON.stringify(expandedIds)); } catch (error) { /* not kept: fine */ }
}
const initiallyExpanded = storedExpandedCards();
document.querySelectorAll(".card").forEach((card) => {
  const header = card.querySelector(":scope > header");
  if (!header) return;
  header.insertAdjacentHTML("afterbegin",
    '<svg class="chevron" viewBox="0 0 16 16" aria-hidden="true"><path d="M4 6l4 4 4-4" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"/></svg>');
  header.setAttribute("role", "button");
  header.tabIndex = 0;
  const expanded = initiallyExpanded.includes(card.id);
  card.classList.toggle("collapsed", !expanded);
  header.setAttribute("aria-expanded", String(expanded));
  header.addEventListener("click", (event) => {
    if (event.target.closest("a, button, input, select")) return;   // controls in a header keep working
    toggleCard(card);
  });
  header.addEventListener("keydown", (event) => {
    if (event.key !== "Enter" && event.key !== " ") return;
    event.preventDefault();
    toggleCard(card);
  });
});
// The top menu opens the card it jumps to and folds all the others
document.querySelectorAll("nav a[href^='#']").forEach((link) => link.addEventListener("click", () => {
  openOnlyCard(document.querySelector(link.getAttribute("href")));
}));

// ------------------------------------------------------------------
//  Wiring up
// ------------------------------------------------------------------
const EYE_SWATCHES = ["#2c8cff", "#3ddc84", "#8a5a2b", "#ff3b30", "#ffb020", "#b05cff", "#e8e6e1"];
EYE_SWATCHES.forEach((swatchHex) => {
  const swatch = document.createElement("button");
  swatch.type = "button";
  swatch.style.background = swatchHex;
  swatch.title = swatchHex;
  swatch.addEventListener("click", () => { form.elements.eyeColor.value = swatchHex; refreshDerived(); });
  byId("eyeSwatches").appendChild(swatch);
});
form.addEventListener("input", refreshDerived);
form.addEventListener("change", refreshDerived);
form.addEventListener("submit", (event) => { event.preventDefault(); saveSettings(); });
byId("importFile").addEventListener("change", (event) => { importSettings(event.target.files[0]); event.target.value = ""; });

const dropzone = byId("dropzone");
dropzone.addEventListener("click", () => byId("firmwareFile").click());
byId("firmwareFile").addEventListener("change", (event) => { uploadFirmware(event.target.files[0]); event.target.value = ""; });
["dragenter", "dragover"].forEach((eventName) => dropzone.addEventListener(eventName, (event) => { event.preventDefault(); dropzone.classList.add("hover"); }));
["dragleave", "drop"].forEach((eventName) => dropzone.addEventListener(eventName, (event) => { event.preventDefault(); dropzone.classList.remove("hover"); }));
dropzone.addEventListener("drop", (event) => uploadFirmware(event.dataTransfer.files[0]));

const imageDropzone = byId("imageDropzone");
imageDropzone.addEventListener("click", () => byId("filePicker").click());
byId("filePicker").addEventListener("change", (event) => { loadChosenFile(event.target.files[0]); event.target.value = ""; });
["dragenter", "dragover"].forEach((eventName) => imageDropzone.addEventListener(eventName, (event) => { event.preventDefault(); imageDropzone.classList.add("hover"); }));
["dragleave", "drop"].forEach((eventName) => imageDropzone.addEventListener(eventName, (event) => { event.preventDefault(); imageDropzone.classList.remove("hover"); }));
imageDropzone.addEventListener("drop", (event) => loadChosenFile(event.dataTransfer.files[0]));
document.querySelectorAll('input[name="fitMode"]').forEach((fitRadio) => fitRadio.addEventListener("change", convertAllFrames));
document.querySelectorAll('input[name="uploadKind"]').forEach((kindRadio) => kindRadio.addEventListener("change", updateKindHints));
byId("saturationBoost").addEventListener("input", () => { byId("saturationValue").textContent = byId("saturationBoost").value + "%"; });
byId("saturationBoost").addEventListener("change", convertAllFrames);
byId("uploadButton").addEventListener("click", uploadCurrent);

loadSettings().catch((error) => toast(error.message, true));
pollStatus();
setInterval(pollStatus, 2000);
setInterval(pollLive, 100);
requestAnimationFrame(animateEyes);
</script>
</body>
</html>
)rawliteral";
